// Δoxa Binarization Framework
// License: CC0 2018, "Freely you have received; freely give." - Matt 10:8
#ifndef GATOS_HPP
#define GATOS_HPP

#include <cmath>
#include "Types.hpp"
#include "Sauvola.hpp"
#include "Palette.hpp"
#include "Image.hpp"
#include "Filter.hpp"
#include "ChanCalc.hpp"


namespace Doxa
{
	/// <summary>
	/// The Gatos binarization workflow: B. Gatos, I. Pratikakis, S.J. Perantonis
	/// This is a 5 step workflow consisting of:
	///		Wiener Filter
	///		Sauvola binarization algorithm
	///		A background estimation based thresholding algorithm
	///		Upsampling and other post-processing measures
	/// 
	/// The optional Upsampling on the fourth step is not currently performed, nor the Post-processing for the fifth step.
	/// </summary>
	/// <remarks>"Adaptive degraded document image binarization", 2005.</remarks>
	class Gatos : public Algorithm<Gatos>
	{
	public:

		void Initialize(const Image& grayScaleImageIn) override
		{
			Algorithm::Initialize(grayScaleImageIn);

			// Step 1 - Pre-processing: Run greyscale through Wiener Filter
			// This does not depend on any parameter, so it is only done once.
			wienerImage = Image(grayScaleImageIn.width, grayScaleImageIn.height);
			Filter::Wiener(wienerImage, Algorithm::grayScaleImageIn, 3);
		}

		void ToBinary(Image& binaryImageOut, const Parameters& parameters = Parameters())
		{
			// Read parameters, utilizing defaults
			const int glyphSize = parameters.Get("glyph", 60);

			// Step 2 - Rough estimation of foreground regions: Apply Sauvola binarization
			Sauvola algorithm;  // TODO - Allow this algorithm to be swapped with any in the library
			algorithm.Initialize(wienerImage);
			algorithm.ToBinary(binaryImageOut, parameters);

			// Step 3 - Background surface estimation
			Image backgroundImage(wienerImage);
			ExtractBackground(backgroundImage, wienerImage, binaryImageOut, (glyphSize * 2) + 1);

			// Step 4 - Final thresholding
			double d, b;
			GatosCalculations(d, b, backgroundImage, wienerImage, binaryImageOut);

			// Move division out of the loop to optimize ThresholdDefault.
			const double invB = 8.0 / b;

			// The threshold only depends on the 8 bit background value, so it is calculated once per value.
			// Our pixel difference is an integer, so comparing it to the threshold's floor gives the same result.
			// A NaN threshold never produces black, so it is stored as an unreachable 256.
			int thresholdLUT[256];
			for (int background = 0; background < 256; ++background)
			{
				//const double threshold = Threshold(background, d, b);
				const double threshold = ThresholdDefault(background, d, invB);

				thresholdLUT[background] = threshold < 256 ? (int)std::floor((std::max)(threshold, -256.0)) : 256;
			}

			for (int index = 0; index < binaryImageOut.size; ++index)
			{
				const Pixel8 background = backgroundImage.data[index];

				binaryImageOut.data[index] = background - wienerImage.data[index] > thresholdLUT[background] ?
					Palette::Black : Palette::White;
			}

			// Step 4.5 - Upsampling
			// This increases your image size.  Not implementing.

			// Step 5 - Post-processing
			// Resulted in a significant loss of detail.  Not providing until refined.
		}

	protected:
		Image wienerImage;

		/// <summary>
		/// Calculates Average Foreground / Background Distance, and Average Background Text Value.
		/// </summary>
		void GatosCalculations(double& averageFgBgDistance, double& averageBgTextValue, const Image& backgroundImage, const Image& filteredImage, const Image& binaryImage) const
		{
			int backgroundCounter = 0;
			int64_t numeratorAverageFgBgDistance = 0; // Calculate Average Foreground / Background Distance
			int64_t numeratorAverageBgTextValue = 0; // Calculate Average Background Text Value

			for (int index = 0; index < binaryImage.size; ++index)
			{
				numeratorAverageFgBgDistance += backgroundImage.data[index] - filteredImage.data[index];

				if (Palette::White == binaryImage.data[index])
				{
					numeratorAverageBgTextValue += backgroundImage.data[index];
					++backgroundCounter;
				}
			}

			averageFgBgDistance = (double)numeratorAverageFgBgDistance / (backgroundImage.size - backgroundCounter);
			averageBgTextValue = (double)numeratorAverageBgTextValue / backgroundCounter;
		}

		inline double Threshold(const int backgroundValue, const double d, const double b, const double q = 0.6, const double p1 = 0.5, const double p2 = 0.8) const
		{
			const double expVal = exp(((-4 * backgroundValue) / (b * (1 - p1))) + ((2 * (1 + p1)) / (1 - p1)));
			return q * d * (((1 - p2) / (1 + expVal)) + p2);
		}

		// An optimized version of Threshold where the default parameters allow for greater simplification
		inline double ThresholdDefault(int backgroundValue, double d, double invB) const
		{
			const double x = 6.0 - invB * backgroundValue;
			return d * (0.48 + 0.12 / (1.0 + std::exp(x)));
		}

		// Note: backgroundImage must be a copy of grayScaleImage.  This avoids us having to set pixels for the background entirely
		void ExtractBackground(Image& backgroundImage, const Image& filteredImage, const Image& binaryImage, const int windowSize = 51) const
		{
			const Pixel8* binary = binaryImage.data;

			// This is usually mathematically described as:
			//     Numerator += B(x, y) * (1 − S(x, y))
			//     Denominator += (1 − S(x, y))
			// This assumes that your binary image's black value is 1, and white 0.
			// The binary image doubles as the mask: White (background) selects pixels.
			ChanMaskedCalc<false>::Iterate(filteredImage, binaryImage, windowSize,
				[&](const int64_t denominator, const int64_t numerator, const int position)
				{
					if (binary[position] == Palette::Black && denominator > 0)
					{
						backgroundImage.data[position] = static_cast<Pixel8>(numerator / denominator);
					}
				});
		}
	};
}


#endif //GATOS_HPP
