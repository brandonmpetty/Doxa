// Δoxa Binarization Framework
// License: CC0 2022, "Freely you have received; freely give." - Matt 10:8
#ifndef PNM_HPP
#define PNM_HPP

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <limits>
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <cassert>
#include "Image.hpp"
#include "Palette.hpp"
#include "Parameters.hpp"
#include "Grayscale.hpp"

namespace Doxa
{
	namespace fs = std::filesystem;

	/// <summary>
	/// Portable Any-Map (PNM)
	/// 
	/// This class will allow you to read and write PNM formatted files natively, without a 3rd party library.
	/// 
	/// Reading a 24 or 32 bit image will automatically convert it into grayscale.
	/// It should be assume that external PNM images are gamma compressed.
	/// See the Grayscale class for more information.
	/// 
	/// File Format Support:
	///		Portable Bitmap (PBM P4)
	///		8bit Portable Graymap (PGM P5)
	///		Portable Pixmap (PPM P6)
	///		Portable Arbitrary-Map (PAM P7) - Supports reading 8 bit Grayscale, 24 bit RGB, and 32 bit RGBA
	/// 
	/// We do not support ASCII formats (P1, P2, or P3) nor 16bit Grayscale.
	/// </summary>
	class PNM
	{
	public:

		/// <summary>
		/// Reads any supported (aka: binary) PNM image from the filesystem.
		/// 24 and 32 bit images will be converted to 8-bit grayscale automatically.
		/// The PNM format specifies 709 gamma compression, but some are know to use sRGB.
		/// When converting to grayscale, this could impact your choice of algorithm.
		/// </summary>
		/// <param name="params">Select a grayscale conversion algorithm via: grayscale</param>
		/// <returns>An 8 bit Image object</returns>
		static Image Read(const std::string& fileLocation, const Parameters& params = Parameters())
		{
			std::ifstream file;
			file.open(fileLocation.c_str(), std::ios::binary);

			PNM pnm;
			Image image;
			pnm.ReadPNM(file, image, params);
			if (!file) throw "PNM: Unable to read the entire file.";

			file.clear();
			file.close(); // Automatically closes, but done explicitly for posterity.

			return image;
		}

		/// <summary>
		/// Writes an 8-bit grayscale Image to the filesystem
		/// </summary>
		static void Write(const Image& image, const std::string& fileLocation)
		{
			if (image.data == nullptr) return;

			std::ofstream file;
			file.open(fileLocation.c_str(), std::ios::binary);

			// Save the file based on file extension
			std::string ext = fs::path(fileLocation).extension().string();
			std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower); // C++, please steal from C#

			PNM pnm;
			if (ext == ".pbm")
			{
				pnm.WriteP4(file, image);
			}
			else if (ext == ".pgm")
			{
				pnm.WriteP5(file, image);
			}
			else if (ext == ".ppm")
			{
				pnm.WriteP6(file, image);
			}
			else if (ext == ".pam")
			{
				pnm.WriteP7(file, image);
			}

			file.clear();
			file.close(); // Automatically closes, but done explicitly for posterity.
		}

	protected:
		// Hide default CTOR
		PNM() {}

		void Read1BitBinary(std::istream& inputStream, Image& image)
		{
			// Each row is always padded to a full byte
			std::vector<uint8_t> row((image.width + 7) / 8);

			for (int y = 0; y < image.height; ++y)
			{
				inputStream.read(reinterpret_cast<char*>(row.data()), row.size());
				Pixel8* pixels = image.data + (y * image.width);

				// 8 pixels at a time: copy the byte into 8 lanes, each lane keeps its own bit (little-endian)
				int x = 0;
				for (; x + 8 <= image.width; x += 8)
				{
					const uint64_t bits = (row[x / 8] * 0x0101010101010101ULL) & 0x0102040810204080ULL;
					const uint64_t white = (~(bits + 0x7F7F7F7F7F7F7F7FULL) & 0x8080808080808080ULL) >> 7;
					const uint64_t eight = white * Palette::White;
					std::memcpy(pixels + x, &eight, sizeof(eight));
				}

				for (; x < image.width; ++x)
				{
					pixels[x] = (row[x / 8] & (0x80 >> (x % 8))) ? Palette::Black : Palette::White;
				}
			}
		}

		void Read8BitBinary(std::istream& inputStream, Image& image)
		{
			inputStream.read(reinterpret_cast<char *>(image.data), image.size);
		}

		/// <summary>
		/// Reads one row at a time, avoiding both a full color image allocation and slow per-byte reads.
		/// </summary>
		template<int Channels>
		void ColorToGrayscale(std::istream& inputStream, Image& image, GrayscaleAlgorithms algorithm)
		{
			std::vector<uint8_t> row(image.width * Channels);

			// The color channels become a single gray channel
			image.depth = 1;
			image.tupleType = TupleTypes::GRAYSCALE;

			// LABDist has an unknown range, so every value is required before it can be normalized
			if (algorithm == GrayscaleAlgorithms::LABDIST)
			{
				std::vector<float> values(image.size);

				for (int y = 0; y < image.height; ++y)
				{
					inputStream.read(reinterpret_cast<char*>(row.data()), row.size());

					const int position = y * image.width;
					Grayscale::LABDistValues(values.data() + position, row.data(), image.width, Channels);
				}

				Grayscale::LABDistNormalize(image.data, values.data(), image.size);
				return;
			}

			for (int y = 0; y < image.height; ++y)
			{
				inputStream.read(reinterpret_cast<char*>(row.data()), row.size());

				const int position = y * image.width;
				Grayscale::ToGrayscale(image.data + position, row.data(), image.width, 1, Channels, algorithm);
			}
		}

		/// <summary>
		/// Reads the next header value, skipping any # comments along the way.
		/// </summary>
		template<typename T>
		static T ReadHeader(std::istream& inputStream)
		{
			while ((inputStream >> std::ws).peek() == '#')
				inputStream.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

			T value{};
			inputStream >> value;
			return value;
		}

		/// <summary>
		/// Allocates the image, once the header is known to describe pixel data the file actually holds.
		/// A corrupt or malicious header could otherwise overflow the image size, or allocate far more than the file.
		/// </summary>
		void Allocate(std::istream& inputStream, Image& image, const int bitsPerPixel)
		{
			if (!inputStream || image.width <= 0 || image.height <= 0 ||
				(int64_t)image.width * image.height > (std::numeric_limits<int>::max)())
				throw "PNM: Invalid image size.";

			// The pixel data must fit in the rest of the file.  Each row is padded to a full byte.
			const int64_t rowBytes = ((int64_t)image.width * bitsPerPixel + 7) / 8;

			const std::streampos start = inputStream.tellg();
			if (start != std::streampos(-1))
			{
				inputStream.seekg(0, std::ios::end);
				const int64_t remaining = inputStream.tellg() - start;
				inputStream.seekg(start);

				if (remaining < rowBytes * image.height) throw "PNM: Unable to read the entire file.";
			}

			image.size = image.width * image.height;
			image.data = new Pixel8[image.size];
		}

		void ReadPNM(std::istream& inputStream, Image& image, const Parameters& params = Parameters())
		{
			const std::string magicNumber = ReadHeader<std::string>(inputStream);

			// Note: We do not currently support the ASCII formats (P1, P2, P3)

			if (magicNumber == "P4") // PBM 1 bit - Binary
			{
				// Read Header
				image.width = ReadHeader<int>(inputStream);
				image.height = ReadHeader<int>(inputStream);
				inputStream.get(); // Skip trailing white space

				// Initialize storage structure
				Allocate(inputStream, image, 1);

				return Read1BitBinary(inputStream, image);
			}
			else if (magicNumber == "P5") // PGM 8 bit - Binary
			{
				// Read Header
				image.width = ReadHeader<int>(inputStream);
				image.height = ReadHeader<int>(inputStream);
				image.maxVal = ReadHeader<int>(inputStream);
				inputStream.get(); // Skip trailing white space

				if (image.maxVal > 255) throw "PNM: 16 bit is not supported.";

				// Initialize storage structure
				Allocate(inputStream, image, 8);

				return Read8BitBinary(inputStream, image);
			}
			else if (magicNumber == "P6") // PPM 24 bit - Binary
			{
				// Read Header
				image.width = ReadHeader<int>(inputStream);
				image.height = ReadHeader<int>(inputStream);
				image.maxVal = ReadHeader<int>(inputStream);
				inputStream.get(); // Skip trailing white space

				if (image.maxVal > 255) throw "PNM: 16 bit is not supported.";

				// Initialize storage structure
				Allocate(inputStream, image, 24);

				auto algorithm = static_cast<GrayscaleAlgorithms>(params.Get("grayscale", (int)GrayscaleAlgorithms::MEAN));
				return ColorToGrayscale<3>(inputStream, image, algorithm);
			}
			else if (magicNumber == "P7") // PAM arbitrary bit - Binary
			{
				// Read Header - The lines may come in any order, and TUPLTYPE is optional
				for (std::string key; inputStream && (key = ReadHeader<std::string>(inputStream)) != "ENDHDR";)
				{
					if (key == "WIDTH") image.width = ReadHeader<int>(inputStream);
					else if (key == "HEIGHT") image.height = ReadHeader<int>(inputStream);
					else if (key == "DEPTH") image.depth = ReadHeader<int>(inputStream);
					else if (key == "MAXVAL") image.maxVal = ReadHeader<int>(inputStream);
					else if (key == "TUPLTYPE") image.tupleType = ReadHeader<std::string>(inputStream);
				}
				inputStream.get(); // Skip trailing white space

				if (image.maxVal > 255) throw "PNM: 16 bit is not supported.";
				if (image.depth != 1 && image.depth != 3 && image.depth != 4) throw "PAM: Unsupported depth.";

				// Initialize storage structure
				Allocate(inputStream, image, 8 * image.depth);

				switch (image.depth)
				{
				case 1:
					// "Such a PAM image has a depth of 1 and maxval 1 where the one sample in each tuple is 0 to represent a black pixel and 1 to represent a white one."
					// We are not supporting B&W at this time because they want 0 = black and 1 = white.  It offends me to even think about writing such a routine.
					// Why not fall back to PBM's 1bit B&W, or 0 for black and 255 for white.  But 8 bits and 1 is suppose to equal white?  Please.
					if (image.tupleType == TupleTypes::BLACK_WHITE && image.maxVal == 1) throw "PAM: Black and White not supported.  Use PBM instead.";

					return Read8BitBinary(inputStream, image);
				case 3:
				{
					auto algorithm = static_cast<GrayscaleAlgorithms>(params.Get("grayscale", (int)GrayscaleAlgorithms::MEAN));
					return ColorToGrayscale<3>(inputStream, image, algorithm);
				}
				case 4:
				{
					if (image.tupleType != TupleTypes::RGBA) throw "PAM: Only 32bit RGBA is supported.";
					auto algorithm = static_cast<GrayscaleAlgorithms>(params.Get("grayscale", (int)GrayscaleAlgorithms::MEAN));
					return ColorToGrayscale<4>(inputStream, image, algorithm);
				}
				}
			}

			throw "Unsupported Format";
		}

		void WriteP4(std::ostream &outputStream, const Image &image)
		{
			outputStream
				<< "P4" << std::endl
				<< image.width << " " << image.height << std::endl;
			
			// Each row is always padded to a full byte
			std::vector<uint8_t> row((image.width + 7) / 8);

			for (int y = 0; y < image.height; ++y)
			{
				std::fill(row.begin(), row.end(), 0);
				const Pixel8* pixels = image.data + (y * image.width);

				// 8 pixels at a time: flag each Black byte, then gather the flags into one byte (little-endian)
				int x = 0;
				for (; x + 8 <= image.width; x += 8)
				{
					uint64_t eight;
					std::memcpy(&eight, pixels + x, sizeof(eight));
					const uint64_t black = ~(((eight & 0x7F7F7F7F7F7F7F7FULL) + 0x7F7F7F7F7F7F7F7FULL) | eight) & 0x8080808080808080ULL;
					row[x / 8] = static_cast<uint8_t>(((black >> 7) * 0x8040201008040201ULL) >> 56);
				}

				for (; x < image.width; ++x)
				{
					if (pixels[x] == Palette::Black) row[x / 8] |= 0x80 >> (x % 8);
				}

				outputStream.write(reinterpret_cast<char*>(row.data()), row.size());
			}
		}

		void WriteP5(std::ostream &outputStream, const Image &image)
		{
			outputStream
				<< "P5" << std::endl
				<< image.width << " " << image.height << std::endl
				<< image.maxVal << std::endl;

			const size_t size = image.size * sizeof(Pixel8);
			outputStream.write(reinterpret_cast<char *>(image.data), size);
		}

		void WriteP6(std::ostream& outputStream, const Image& image)
		{
			outputStream
				<< "P6" << std::endl
				<< image.width << " " << image.height << std::endl
				<< image.maxVal << std::endl;

			// The gray value is repeated for each color channel
			std::vector<uint8_t> row(image.width * 3);

			for (int y = 0; y < image.height; ++y)
			{
				const Pixel8* pixels = image.data + (y * image.width);

				for (int x = 0; x < image.width; ++x)
				{
					row[x * 3] = row[x * 3 + 1] = row[x * 3 + 2] = pixels[x];
				}

				outputStream.write(reinterpret_cast<char*>(row.data()), row.size());
			}
		}

		void WriteP7(std::ostream &outputStream, const Image &image)
		{
			assert(image.depth == 1); // We are only supporting 8 bit for now

			outputStream
				<< "P7" << std::endl
				<< "WIDTH " << image.width << std::endl
				<< "HEIGHT " << image.height << std::endl
				<< "DEPTH " << image.depth << std::endl
				<< "MAXVAL " << image.maxVal << std::endl
				<< "TUPLTYPE " << image.tupleType << std::endl
				<< "ENDHDR" << std::endl;

			const size_t size = image.size * sizeof(Pixel8);
			outputStream.write(reinterpret_cast<char *>(image.data), size);
		}
	};
}


#endif // PNM_HPP
