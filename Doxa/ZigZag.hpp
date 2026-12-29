// Δoxa Binarization Framework
// License: CC0 2026, "Freely you have received; freely give." - Matt 10:8
#ifndef ZIGZAG_HPP
#define ZIGZAG_HPP

#include <cstdint>
#include <cmath>
#include <algorithm>
#include "Algorithm.hpp"
#include "ChanCalc.hpp"
#include "LocalWindow.hpp"
#include "Otsu.hpp"


namespace Doxa
{
	/// <summary>
	/// The ZigZag Algorithm: Jean-Luc Bloechle, Jean Hennebert, Christophe Gisler
	///
	/// Core algorithm:
	///
	///   1. First pass: the mean of each pixel's local window is scaled by 'weight'.  A pixel that
	///      is darker than that weighted mean is likely text and is masked out.
	///   2. Second pass: the background estimate (BGE) is the mean of only the unmasked pixels in
	///      the same window.
	///   3. Foreground extraction: a pixel at or above its BGE becomes white (255).  Otherwise it is
	///      normalized, stretching [0, BGE] up to the full range:  pixel * 256 / BGE
	///   4. Binarization: Otsu's global threshold is applied to the extracted foreground.
	///
	/// Two details come from the authors' released implementation rather than the paper: Otsu's
	/// histogram is taken over the page's interior, leaving 10% of each edge out, and pixels
	/// strictly below the threshold become black.
	///
	/// The paper's binarization mode upsamples the foreground two-fold before Otsu, to keep finer
	/// detail.  That is not done here: the output is the same size as the input.
	///
	/// Defaults follow the authors' released implementation: the window is chosen from the image,
	/// one window per 45 pixels of diagonal clamped to [20, 250], and weight = 0.9.  The paper
	/// instead uses a representative window size of 30 and a weight of 1.0, suggesting a weight
	/// between 0.5 and 1.0 for textured backgrounds and historical documents, and finding 0.6 best
	/// on its historical set.
	/// </summary>
	/// <remarks>"ZigZag: A Robust Adaptive Approach to Non-Uniformly Illuminated Document Image Binarization", 2024.</remarks>
	class ZigZag : public Algorithm<ZigZag>
	{
	public:

		void ToBinary(Image& binaryImageOut, const Parameters& parameters = Parameters())
		{
			// Read parameters, utilizing defaults
			const int windowSize = parameters.Get("window",
				AutoWindowSize(Algorithm::grayScaleImageIn.width, Algorithm::grayScaleImageIn.height));
			const double weight = parameters.Get("weight", 0.9);

			// The foreground is its own image, so the input is fully read before the output is written
			Image foreground(Algorithm::grayScaleImageIn.width, Algorithm::grayScaleImageIn.height);
			ExtractForeground(foreground, Algorithm::grayScaleImageIn, windowSize, weight);

			unsigned int histogram[Otsu::HISTOGRAM_SIZE];
			const int count = Histogram(histogram, foreground, 10);

			Otsu otsu;
			const Pixel8 threshold = otsu.Algorithm(histogram, count);

			// The paper does not say which side the threshold itself falls on; black strictly below it
			for (int idx = 0; idx < foreground.size; ++idx)
			{
				binaryImageOut.data[idx] = foreground.data[idx] < threshold ? Palette::Black : Palette::White;
			}
		}

		/// <summary>
		/// The authors' default window size: one window per 45 pixels of image diagonal, clamped to
		/// [20, 250], so the window stays proportional to the page whatever the resolution.
		/// </summary>
		/// <param name="width">Image width</param>
		/// <param name="height">Image height</param>
		/// <returns>Window size</returns>
		static int AutoWindowSize(const int width, const int height)
		{
			const double diagonal = std::sqrt(static_cast<double>(width) * width + static_cast<double>(height) * height);
			return std::clamp(static_cast<int>(std::floor(diagonal / 45 + 0.5)), 20, 250);
		}

		/// <summary>
		/// Removes the estimated background, leaving the normalized grayscale foreground.
		/// This is the paper's grayscale output mode, the image Otsu is applied to.
		/// </summary>
		/// <param name="foregroundImageOut">Preallocated image, the same size as the input, which receives the foreground</param>
		/// <param name="grayScaleImageIn">Grayscale input image</param>
		/// <param name="windowSize">Local window size; the window reaches windowSize / 2 pixels on each side</param>
		/// <param name="weight">Scales the first pass mean; lower values mask out fewer pixels as text</param>
		static void ExtractForeground(Image& foregroundImageOut, const Image& grayScaleImageIn, const int windowSize, const double weight)
		{
			const Pixel8* input = grayScaleImageIn.data;
			Pixel8* output = foregroundImageOut.data;

			// First pass: mask in (White) the pixels likely to be background, those at or above the weighted local mean
			Image backgroundMask(grayScaleImageIn.width, grayScaleImageIn.height);
			ChanMeanCalc meanCalc;
			meanCalc.Iterate(grayScaleImageIn, windowSize, [&](const double& mean, const int position) {
				backgroundMask.data[position] = input[position] >= weight * mean ? Palette::White : Palette::Black;
			});

			// Second pass: the background estimate is the mean of the background pixels in the window
			ChanMaskedCalc<>::Iterate(grayScaleImageIn, backgroundMask, windowSize,
				[&](const int64_t count, const int64_t sum, const int position) {
					const Pixel8 pixel = input[position];

					// A window without any background pixels offers no estimate, so the pixel is left as is
					if (count == 0)
					{
						output[position] = pixel;
						return;
					}

					const double background = static_cast<double>(sum) / count;

					// Background removal and foreground normalization.  Since pixel < background, the
					// normalized value stays below 256.
					output[position] = pixel >= background ?
						Palette::White :
						static_cast<Pixel8>(pixel * 256 / background);
				});
		}

		/// <summary>
		/// Histogram of the foreground's interior, the pixels Otsu's threshold is chosen from.
		///
		/// NOTE: Not mentioned in paper, but only in the reference implementation.
		///   It provides marginally better results, but more importantly gets equivalent results.
		/// </summary>
		/// <param name="histogramOut">Receives the count of each gray level</param>
		/// <param name="foregroundImageIn">Extracted foreground</param>
		/// <param name="marginPercent">Percent of the width and height left out at each edge</param>
		/// <returns>The number of pixels counted</returns>
		static int Histogram(unsigned int histogramOut[Otsu::HISTOGRAM_SIZE], const Image& foregroundImageIn, const int marginPercent)
		{
			const int marginX = foregroundImageIn.width * marginPercent / 100;
			const int marginY = foregroundImageIn.height * marginPercent / 100;
			const Region interior(marginX, marginY, foregroundImageIn.width - 1 - marginX, foregroundImageIn.height - 1 - marginY);

			std::fill(histogramOut, histogramOut + Otsu::HISTOGRAM_SIZE, 0u);
			LocalWindow::Iterate(foregroundImageIn.width, interior, [&](const int& position) {
				++histogramOut[foregroundImageIn.data[position]];
			});

			return interior.Area();
		}
	};
}


#endif //ZIGZAG_HPP
