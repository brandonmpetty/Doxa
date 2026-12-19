// Δoxa Binarization Framework
// License: CC0 2018, "Freely you have received; freely give." - Matt 10:8
#ifndef INTEGRALIMAGEMEANVARIANCECALC_HPP
#define INTEGRALIMAGEMEANVARIANCECALC_HPP

#include <vector>
#include "Image.hpp"
#include "Palette.hpp"
#include "Region.hpp"
#include "LocalWindow.hpp"


namespace Doxa
{
	typedef std::vector<int64_t> IntegralImage;

	/// <summary>
	/// The Shafait Algorithm: Faisal Shafait, Daniel Keysers, Thomas M. Breuel
	/// An integral image based calculator for calculating Mean, Population Variance.
	/// 
	/// Note: For extremely large images, this algorithm will fail.
	/// This algorithm has been replaced by Chan.  Chan is roughly 3x faster, consumes a fraction of the memory,
	/// and allows for large image processing.
	/// </summary>
	/// <remarks>"Efficient Implementation of Local Adaptive Thresholding Techniques Using Integral Images", 2008.</remarks>
	class IntegralImageMeanVarianceCalc
	{
	public:

		template<typename Algorithm>
		void Process(Image& binaryImageOut, const Image& grayScaleImageIn, const int windowSize, Algorithm algorithm)
		{
			Iterate(grayScaleImageIn, windowSize, [&](const double& mean, const double& variance, const int& index) {
				binaryImageOut.data[index] =
					grayScaleImageIn.data[index] <= algorithm(mean, variance, index) ?
						Palette::Black : Palette::White;
			});
		}

		template<typename Processor>
		void Iterate(const Image& grayScaleImageIn, const int windowSize, Processor processor)
		{
			const int imageWidth = grayScaleImageIn.width;

			// Initialize Integral Images
			IntegralImage integralImage(grayScaleImageIn.size), integralSqrImage(grayScaleImageIn.size);
			BuildIntegralImages(integralImage, integralSqrImage, grayScaleImageIn);

			// Run our binarization algorithm
			double mean, variance;
			LocalWindow::Iterate(grayScaleImageIn, windowSize, [&](const Region& window, const int& index) {
				CalculateMeanVariance(mean, variance, imageWidth, integralImage, integralSqrImage, window);

				return processor(mean, variance, index);
			});
		}

		inline void CalculateMeanVariance(double& mean, double& variance, const int imageWidth, const IntegralImage& integralImage, const IntegralImage& integralSqrImage, const Region& window) const
		{
			// Note: This data type has a large impact on performance.
			double diff, sqdiff;
			CalculateDiffs(diff, sqdiff, imageWidth, integralImage, integralSqrImage, window);

			// Get the Mean and Variance using our Shafait inspired algorithm
			const int area = window.Area();
			mean = diff / area;
			
			// Sample Variance
			//variance = (sqdiff - diff*diff / area) / (area - 1);

			// Population Variance
			variance = (sqdiff / area) - (mean * mean);
		}

		inline void CalculateDiffs(double& diff, double& sqdiff, const int imageWidth, const IntegralImage& integralImage, const IntegralImage& integralSqrImage, const Region& window) const
		{
			// Optimization Note: With MSVC, simplifying this to match MeanCalculator::CalculateDiffs incurred a small performance hit.

			const int bottomRight = (window.bottomRight.y * imageWidth) + window.bottomRight.x;

			if (window.upperLeft.x)
			{
				const int bottomLeft = (window.bottomRight.y * imageWidth) + (window.upperLeft.x - 1);

				if (window.upperLeft.y)
				{
					const int upperRight = ((window.upperLeft.y - 1) * imageWidth) + window.bottomRight.x;
					const int upperLeft = ((window.upperLeft.y - 1) * imageWidth) + (window.upperLeft.x - 1);

					diff = (integralImage[bottomRight] + integralImage[upperLeft]) - (integralImage[upperRight] + integralImage[bottomLeft]);
					sqdiff = (integralSqrImage[bottomRight] + integralSqrImage[upperLeft]) - (integralSqrImage[upperRight] + integralSqrImage[bottomLeft]);
				}
				else
				{
					diff = integralImage[bottomRight] - integralImage[bottomLeft];
					sqdiff = integralSqrImage[bottomRight] - integralSqrImage[bottomLeft];
				}
			}
			else
			{
				if (window.upperLeft.y)
				{
					const int upperRight = ((window.upperLeft.y - 1) * imageWidth) + window.bottomRight.x;

					diff = integralImage[bottomRight] - integralImage[upperRight];
					sqdiff = integralSqrImage[bottomRight] - integralSqrImage[upperRight];
				}
				else
				{
					diff = integralImage[bottomRight];
					sqdiff = integralSqrImage[bottomRight];
				}
			}
		}

		/// <summary>
		/// Builds both integral images in a single pass, without any temporary images.
		/// Each value is the running sum of its row plus the integral value above it.
		/// </summary>
		void BuildIntegralImages(IntegralImage& integralImage, IntegralImage& integralSqrImage, const Image& grayScaleImage)
		{
			const int width = grayScaleImage.width;

			for (int y = 0, idx = 0; y < grayScaleImage.height; ++y)
			{
				int64_t rowSum = 0;
				int64_t rowSqrSum = 0;

				for (int x = 0; x < width; ++x, ++idx)
				{
					const int64_t value = grayScaleImage.data[idx];
					rowSum += value;
					rowSqrSum += value * value;

					integralImage[idx] = (y ? integralImage[idx - width] : 0) + rowSum;
					integralSqrImage[idx] = (y ? integralSqrImage[idx - width] : 0) + rowSqrSum;
				}
			}
		}
	};
}


#endif //INTEGRALIMAGEMEANVARIANCECALC_HPP
