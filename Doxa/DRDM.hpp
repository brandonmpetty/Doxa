// Δoxa Binarization Framework
// License: CC0 2026, "Freely you have received; freely give." - Matt 10:8
#ifndef DRDM_HPP
#define DRDM_HPP

#include <algorithm>
#include <cstring>
#include <limits>
#include <vector>
#include "Image.hpp"
#include "Palette.hpp"
#include "Region.hpp"
#include "LocalWindow.hpp"


namespace Doxa
{
	/// <summary>
	/// The Distance-Reciprocal Distortion Measure (DRDM) Algorithm: Haiping Lu, Jian Wang, A.C. Kot, Y.Q. Shi
	///
    /// Accuracy Note:
    /// This implementation will differ from the DIBO metrics implementation by roughly ~1e-5.
    /// Their MATLAB implemenation suffers from float drift while ours offers full precision.
    /// Cause: Their "sum_DRDk = sum_DRDk + DRDk" accumulates the ENTIRE image in float32.
    /// Real world exmple: Our 1.9521414 (1.9521) vs DIBCO Metrics 1.9521665 (1.9522)
    /// 
    /// Also, the original author's MATLAB implementation, Haiping Lu, over penalizes edge pixels in a way that
    /// would make following its implementation differ too greatly from DIBCO's numbers.
    /// 
    /// </summary>
	/// <remarks>"An Objective Distortion Measure for Binary Document Images Based on Human Visual Perception", 2002.</remarks>
	class DRDM
	{
	public:
		static double CalculateDRDM(const Image& controlImage, const Image& experimentImage)
		{
			const uint64_t sumDRDk = SumDRDkForMismatchedPixels(controlImage, experimentImage);

			const unsigned int nubn = NUBN(controlImage);

			// No mixed 8x8 blocks in the ground truth (blank, or smaller than 8x8).  Prevent divide by zero.
			if (nubn == 0) return sumDRDk == 0 ? 0.0 : std::numeric_limits<double>::infinity();

			// The weights are pre-scaled by 1e9 (see Wm), so divide it back out here.
			return sumDRDk / (double)(nubn * 1000000000ULL);
		}

	protected:
        static constexpr int N = 5;
        static constexpr int R = N / 2;

        // Normalized Weighted Matrix (reciprocal Euclidean distance to the center, normalized to sum of 1).
        // Values are pre-multiplied by 1,000,000,000 so the whole calculation stays in exact integers and
        // avoids the floating-point drift described above. 9 significant figures track DRDM to ~1e-9.
        //
        // Overflow: This supports images up to ~1.8e10 pixels (~135000 x 135000) - an 18 gigapixel image.
        static constexpr uint32_t Wm[N * N] = {
            25582088, 32359066, 36178535, 32359066, 25582088,
            32359066, 51164175, 72357071, 51164175, 32359066,
            36178535, 72357071,        0, 72357071, 36178535,
            32359066, 51164175, 72357071, 51164175, 32359066,
            25582088, 32359066, 36178535, 32359066, 25582088
        };

        /// <summary>
		/// Sum DRDk for all mismatched pixels between control and experiment images.
        /// This is an optimized algorithm.
		/// </summary>
        static uint64_t SumDRDkForMismatchedPixels(const Image& control, const Image& experiment)
        {
            uint64_t sum = 0;
            const int w = control.width;
            const int h = control.height;

            const Pixel8* ctl = control.data;
            const Pixel8* exp = experiment.data;

            for (int y = 0; y < h; ++y)
            {
                const int row = y * w;

                // Clamp region - Y
                const int y0 = (y - R < 0) ? 0 : y - R;
                const int y1 = (y + R >= h) ? h - 1 : y + R;
                const bool interiorY = y - R >= 0 && y + R < h;

                for (int x = 0; x < w; ++x)
                {
                    // Skip 8 matching pixels at once.  Most pixels match.
                    if (x + 7 < w)
                    {
                        uint64_t c, e;
                        std::memcpy(&c, ctl + row + x, 8);
                        std::memcpy(&e, exp + row + x, 8);

                        if (c == e)
                        {
                            x += 7;
                            continue;
                        }
                    }

                    const Pixel8 g = exp[row + x];

                    if (ctl[row + x] == g)
                        continue;

                    uint32_t localSum = 0;

                    // Interior: the whole window is inside the image, so a fixed loop
                    if (interiorY && x - R >= 0 && x + R < w)
                    {
                        const Pixel8* px = ctl + row - (R * w) + x - R;

                        for (int wy = 0; wy < N; ++wy, px += w)
                            for (int wx = 0; wx < N; ++wx)
                                localSum += Wm[wy * N + wx] * (px[wx] != g);

                        sum += localSum;
                        continue;
                    }

                    // Clamp region - X
                    const int x0 = (x - R < 0) ? 0 : x - R;
                    const int x1 = (x + R >= w) ? w - 1 : x + R;

                    // Walk neighborhood
                    for (int ny = y0; ny <= y1; ++ny)
                    {
                        const int base = ny * w;
                        const int wy = ny - (y - R);
                        const int wyRow = wy * 5;

                        for (int nx = x0; nx <= x1; ++nx)
                        {                    
                            const int wx = nx - (x - R);

                            // Compute weight index
                            const uint32_t weight = Wm[wyRow + wx];

                            // Branchless add:
                            localSum += weight * (ctl[base + nx] != g);
                        }
                    }

                    sum += localSum;
                }
            }

            return sum;
        }


        /// <summary>
        /// Calculate the number of non-uniform MxM windows (both white and black pixels).
        /// 
        /// This uses an over-engineered set of algorithms that attempt to make this otherwise
        /// simple calculation as fast as possible.  Because M = 8 is a standard, this path
        /// has been optimized.
        /// 
        /// NOTE: DIBCO Metrics do not process partial windows
        /// NOTE: DRDM defaults to 8x8 windows, which DIBCO Metrics uses
        /// 
        /// </summary>
		static unsigned int NUBN(const Image& controlImage, const int M = 8)
		{
		    // Use optimized path for standard 8x8 blocks
            if (M == 8)
                return NUBN_8x8(controlImage);
			
			return NUBN_STD(controlImage, M);
		}

        /// <summary>
        /// Calculate the number of non-uniform NxN windows (both white and black pixels).
        /// NOTE: DIBCO Metrics do not process partial windows
        /// 
        /// Algorithm
        /// This is a memory optimized algorithm that iterates through an image pixel by pixel
        /// not window by window.  It has many early exit optimizations.
        /// 
        /// To accomplish this it stores a special row for keeping track of the state of each
        /// window as we iterate across each window.
        /// 
        /// </summary>
        static int NUBN_STD(const Image& controlImage, int N)
        {
            const int numWindowCols = controlImage.width / N;
            const int numWindowRows = controlImage.height / N;
    
            if (numWindowCols == 0 || numWindowRows == 0)
            {
                return 0;
            }

            constexpr int MIXED = -1;  // Sentinel: valid sums are always >= 0
            const int whiteRowSum = 255 * N;
    
            std::vector<int> expected(numWindowCols);
            int totalMixed = 0;
    
            const uint8_t* bandPtr = controlImage.data;
            const int bandStride = N * controlImage.width;
    
            for (int wy = 0; wy < numWindowRows; ++wy)
            {
                int mixedCount = 0;
                const uint8_t* px = bandPtr;
        
                // === Row 0: Classify all windows ===
                for (int wx = 0; wx < numWindowCols; ++wx)
                {
                    int sum = 0;
                    for (int i = 0; i < N; ++i)
                    {
                        sum += px[i];
                    }
                    px += N;
            
                    if (sum == 0 || sum == whiteRowSum)
                    {
                        expected[wx] = sum;
                    } 
                    else
                    {
                        expected[wx] = MIXED;
                        ++mixedCount;
                    }
                }
        
                // === Rows 1 to N-1: Verify uniformity ===
                const Pixel8* rowPtr = bandPtr + controlImage.width;
                for (int localY = 1; localY < N; ++localY)
                {
                    if (mixedCount == numWindowCols) break;
            
                    px = rowPtr;
                    for (int wx = 0; wx < numWindowCols; ++wx)
                    {
                        const int exp = expected[wx];
                        if (exp == MIXED) {
                            px += N;
                            continue;
                        }
                
                        int sum = 0;
                        for (int i = 0; i < N; ++i)
                        {
                            sum += px[i];
                        }
                        px += N;
                
                        if (sum != exp)
                        {
                            expected[wx] = MIXED;
                            ++mixedCount;
                        }
                    }

                    rowPtr += controlImage.width;
                }
        
                totalMixed += mixedCount;
                bandPtr += bandStride;
            }
    
            return totalMixed;
        }

        /// <summary>
        /// Calculate the number of non-uniform 8x8 windows
        /// NOTE: DIBCO Metrics do not process partial windows
        /// 
        /// Algorithm
        /// Each 8 pixel block row is read as one 64 bit word.  A block is uniform when its
        /// first row is all black or all white, and every other row matches it.
        /// This is as fast as SIMD, without needing SIMD.
        /// 
        /// </summary>
        static int NUBN_8x8(const Image& controlImage)
        {
            constexpr int M = 8;
            const int stride = controlImage.width;
            int nubn = 0;

            for (int y = 0; y + M <= controlImage.height; y += M)
            {
                const Pixel8* blockPtr = controlImage.data + y * stride;

                for (int x = 0; x + M <= stride; x += M, blockPtr += M)
                {
                    uint64_t first;
                    std::memcpy(&first, blockPtr, M);

                    bool uniform = (first == 0 || first == ~0ULL);
                    for (int row = 1; uniform && row < M; ++row)
                    {
                        uint64_t next;
                        std::memcpy(&next, blockPtr + row * stride, M);
                        uniform = (next == first);
                    }

                    if (!uniform) ++nubn;
                }
            }

            return nubn;
        }
	};
}


#endif //DRDM_HPP
