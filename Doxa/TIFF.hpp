// Δoxa Binarization Framework
// License: CC0 2026, "Freely you have received; freely give." - Matt 10:8
#ifndef TIFF_HPP
#define TIFF_HPP

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <utility>
#include <vector>
#include "Image.hpp"
#include "Palette.hpp"

namespace Doxa
{
	namespace CCITT
	{
		/// <summary>
		/// A Huffman code, built from its bit string so the tables read exactly like the standard.
		/// </summary>
		struct Code
		{
			uint16_t bits = 0;
			uint8_t length = 0;

			constexpr Code(const char* code)
			{
				for (; code[length]; ++length) bits = static_cast<uint16_t>((bits << 1) | (code[length] - '0'));
			}
		};

		// ITU-T T.4 run length codes: terminating codes for runs of 0 to 63 pixels
		inline constexpr Code WhiteTerminating[64] = {
			"00110101", "000111", "0111", "1000", "1011", "1100", "1110", "1111",
			"10011", "10100", "00111", "01000", "001000", "000011", "110100", "110101",
			"101010", "101011", "0100111", "0001100", "0001000", "0010111", "0000011", "0000100",
			"0101000", "0101011", "0010011", "0100100", "0011000", "00000010", "00000011", "00011010",
			"00011011", "00010010", "00010011", "00010100", "00010101", "00010110", "00010111", "00101000",
			"00101001", "00101010", "00101011", "00101100", "00101101", "00000100", "00000101", "00001010",
			"00001011", "01010010", "01010011", "01010100", "01010101", "00100100", "00100101", "01011000",
			"01011001", "01011010", "01011011", "01001010", "01001011", "00110010", "00110011", "00110100"
		};

		inline constexpr Code BlackTerminating[64] = {
			"0000110111", "010", "11", "10", "011", "0011", "0010", "00011",
			"000101", "000100", "0000100", "0000101", "0000111", "00000100", "00000111", "000011000",
			"0000010111", "0000011000", "0000001000", "00001100111", "00001101000", "00001101100", "00000110111", "00000101000",
			"00000010111", "00000011000", "000011001010", "000011001011", "000011001100", "000011001101", "000001101000", "000001101001",
			"000001101010", "000001101011", "000011010010", "000011010011", "000011010100", "000011010101", "000011010110", "000011010111",
			"000001101100", "000001101101", "000011011010", "000011011011", "000001010100", "000001010101", "000001010110", "000001010111",
			"000001100100", "000001100101", "000001010010", "000001010011", "000000100100", "000000110111", "000000111000", "000000100111",
			"000000101000", "000001011000", "000001011001", "000000101011", "000000101100", "000001011010", "000001100110", "000001100111"
		};

		// Makeup codes for runs of 64 to 1728 pixels, in steps of 64
		inline constexpr Code WhiteMakeup[27] = {
			"11011", "10010", "010111", "0110111", "00110110", "00110111", "01100100", "01100101", "01101000",
			"01100111", "011001100", "011001101", "011010010", "011010011", "011010100", "011010101", "011010110",
			"011010111", "011011000", "011011001", "011011010", "011011011", "010011000", "010011001", "010011010",
			"011000", "010011011"
		};

		inline constexpr Code BlackMakeup[27] = {
			"0000001111", "000011001000", "000011001001", "000001011011", "000000110011", "000000110100", "000000110101",
			"0000001101100", "0000001101101", "0000001001010", "0000001001011", "0000001001100", "0000001001101",
			"0000001110010", "0000001110011", "0000001110100", "0000001110101", "0000001110110", "0000001110111",
			"0000001010010", "0000001010011", "0000001010100", "0000001010101", "0000001011010", "0000001011011",
			"0000001100100", "0000001100101"
		};

		// Makeup codes for runs of 1792 to 2560 pixels, shared by both colors
		inline constexpr Code ExtendedMakeup[13] = {
			"00000001000", "00000001100", "00000001101", "000000010010", "000000010011", "000000010100", "000000010101",
			"000000010110", "000000010111", "000000011100", "000000011101", "000000011110", "000000011111"
		};

		// ITU-T T.6 mode codes. Vertical codes are indexed by a1 - b1 + 3.
		inline constexpr Code Pass = "0001";
		inline constexpr Code Horizontal = "001";
		inline constexpr Code Vertical[7] = { "0000010", "000010", "010", "1", "011", "000011", "0000011" };
		inline constexpr Code EOL = "000000000001";
	}

	/// <summary>
	/// Tagged Image File Format (TIFF)
	///
	/// This class will allow you to write a binary image as a 1-bit TIFF with CCITT Group 4 compression,
	/// natively, without a 3rd party library.  Group 4 (ITU-T T.6) is the standard for archiving black
	/// and white documents, and a common way to compare how compressible the output of a binarization
	/// algorithm is (as used by the DocEng binarization contest).
	///
	/// This implementation has a 4% size reduction compared to Pillow's TIFF output.
	/// Our TIFF G4 is roughly 5.4x faster than Pillow in Python.
	/// Our TIFF G4 is roughly 2.3-4x faster than libtiff 4.7.1 (/O2 /Ob2) in C++ (MSVC).
	/// </summary>
	class TIFF
	{
	public:

		/// <summary>
		/// Writes a binary Image to the filesystem as a Group 4 compressed TIFF
		/// </summary>
		static void Write(const Image& image, const std::string& fileLocation)
		{
			if (image.data == nullptr) return;

			std::ofstream file;
			file.open(fileLocation.c_str(), std::ios::binary);

			TIFF tiff;
			tiff.WriteG4(file, image);

			file.close(); // Automatically closes, but done explicitly for posterity.
		}

	protected:
		// Hide default CTOR
		TIFF() {}

		/// <summary>
		/// Packs codes into bytes, most significant bit first.
		/// It writes through a raw pointer without bounds checks, so the caller makes room first.
		/// </summary>
		struct BitWriter
		{
			uint8_t* out = nullptr;	// The next byte to write
			uint64_t buffer = 0;	// The low count bits are waiting to be written
			unsigned count = 0;

			void Put(const CCITT::Code& code)
			{
				buffer = (buffer << code.length) | code.bits;
				count += code.length;

				// Store the next 2 bytes whether or not they are complete, then step past the complete ones.
				// Fewer than 8 bits wait between codes and no code is longer than 13 bits, so at most 2 complete at once.
				// Not branching on how many bytes are ready matters, as that branch is unpredictable.
				const uint64_t aligned = buffer << (64 - count);
				out[0] = static_cast<uint8_t>(aligned >> 56);
				out[1] = static_cast<uint8_t>(aligned >> 48);
				out += count / 8;
				count %= 8;
			}
		};

		/// <summary>
		/// Writes a little-endian TIFF: the header, one directory, the resolution, then the image as a single strip.
		/// </summary>
		void WriteG4(std::ostream& outputStream, const Image& image)
		{
			const std::vector<uint8_t> strip = EncodeG4(image);

			constexpr uint16_t SHORT = 3, LONG = 4, RATIONAL = 5;
			constexpr uint32_t entries = 12;
			constexpr uint32_t directoryOffset = 8;
			constexpr uint32_t resolutionOffset = directoryOffset + 2 + entries * 12 + 4;
			constexpr uint32_t stripOffset = resolutionOffset + 8;

			std::vector<uint8_t> header;
			header.reserve(stripOffset);

			auto put16 = [&](uint32_t value) { header.push_back(uint8_t(value)); header.push_back(uint8_t(value >> 8)); };
			auto put32 = [&](uint32_t value) { put16(value); put16(value >> 16); };

			// A SHORT is stored in the first 2 bytes of the value field, which is how a little-endian LONG lays it out
			auto entry = [&](uint16_t tag, uint16_t type, uint32_t value) { put16(tag); put16(type); put32(1); put32(value); };

			header.insert(header.end(), { 'I', 'I', 42, 0 });
			put32(directoryOffset);

			put16(entries);
			entry(256, LONG, image.width);				// ImageWidth
			entry(257, LONG, image.height);				// ImageLength
			entry(258, SHORT, 1);						// BitsPerSample
			entry(259, SHORT, 4);						// Compression: CCITT Group 4
			entry(262, SHORT, 0);						// PhotometricInterpretation: WhiteIsZero
			entry(273, LONG, stripOffset);				// StripOffsets
			entry(277, SHORT, 1);						// SamplesPerPixel
			entry(278, LONG, image.height);				// RowsPerStrip
			entry(279, LONG, (uint32_t)strip.size());	// StripByteCounts
			entry(282, RATIONAL, resolutionOffset);		// XResolution
			entry(283, RATIONAL, resolutionOffset);		// YResolution, sharing the same value
			entry(296, SHORT, 1);						// ResolutionUnit: none, as an Image has no physical size
			put32(0);									// No further directories

			// Resolution: 1/1
			put32(1);
			put32(1);

			outputStream.write(reinterpret_cast<const char*>(header.data()), header.size());
			outputStream.write(reinterpret_cast<const char*>(strip.data()), strip.size());
		}

		/// <summary>
		/// Encodes the image as CCITT Group 4.
		/// Each row is coded by where its color changes relative to the row above, starting from an imaginary white row.
		/// </summary>
		static std::vector<uint8_t> EncodeG4(const Image& image)
		{
			// Even at worst, a 53 bit horizontal mode for every 2 changes plus a pass for every 2 changes above,
			// a row codes to under 4 bytes per pixel. Making that much room before each row lets BitWriter skip bounds checks.
			const size_t rowBytes = 4 * static_cast<size_t>(image.width) + 8;

			std::vector<uint8_t> strip;
			size_t size = 0;
			BitWriter writer;

			// Every row can hold up to one change per pixel, plus one past its end, plus the end of row markers
			std::vector<int> reference(image.width + 4, image.width), coding(image.width + 4);

			for (int y = 0; y < image.height; ++y)
			{
				strip.resize(size + rowBytes);
				writer.out = strip.data() + size;

				FindChanges(coding.data(), image.data + (y * image.width), image.width);
				writer = EncodeRow(writer, coding.data(), reference.data(), image.width);
				std::swap(coding, reference);

				size = writer.out - strip.data();
			}

			strip.resize(size + 8);
			writer.out = strip.data() + size;

			// End of facsimile block, then 7 bits of padding to complete the last byte, if one is partial
			writer.Put(CCITT::EOL);
			writer.Put(CCITT::EOL);
			writer.Put("0000000");

			strip.resize(writer.out - strip.data());
			return strip;
		}

		/// <summary>
		/// Lists the positions where a row changes color, as if it started white.
		/// Even entries are changes to black, odd entries are changes to white.
		/// The list ends with three entries of the row width, so the encoder never reads past it.
		/// </summary>
		static void FindChanges(int* changes, const Pixel8* row, const int width)
		{
			uint64_t previous = 0;	// The black bit of the pixel before, as each row starts white

			// 64 pixels at a time, one bit each
			for (int x = 0; x < width; x += 64)
			{
				const uint64_t black = BlackBits(row + x, (std::min)(64, width - x));

				// A change is a pixel whose color differs from the pixel before it.
				// Past the end counts as white, so a row ending black lists a change at its width, which is harmless.
				uint64_t changed = black ^ ((black << 1) | previous);
				previous = black >> 63;

				for (; changed != 0; changed &= changed - 1) *changes++ = x + LowestBit(changed);
			}

			changes[0] = changes[1] = changes[2] = width;
		}

		/// <summary>
		/// Flags the Black pixels among the next count, up to 64, one bit each, the first pixel being the lowest bit.
		/// </summary>
		static uint64_t BlackBits(const Pixel8* pixels, const int count)
		{
			// The end of a row
			if (count < 64)
			{
				uint64_t black = 0;
				for (int i = 0; i < count; ++i) black |= uint64_t(pixels[i] == Palette::Black) << i;
				return black;
			}

			uint64_t notBlack = 0;

			for (int i = 0; i < 8; ++i)
			{
				uint64_t eight;
				std::memcpy(&eight, pixels + 8 * i, sizeof(eight));

				// 0x80 in each byte that is not Black (0x00), without carries between bytes, then gathered into one byte (little-endian)
				const uint64_t flags = (((eight & 0x7F7F7F7F7F7F7F7FULL) + 0x7F7F7F7F7F7F7F7FULL) | eight) & 0x8080808080808080ULL;
				notBlack |= ((flags * 0x0002040810204081ULL) >> 56) << (8 * i);
			}

			return ~notBlack;
		}

		/// <summary>
		/// The index of the lowest set bit.
		/// Isolated and multiplied by a de Bruijn sequence, each bit puts a unique pattern in the top 6 bits.
		/// </summary>
		static int LowestBit(const uint64_t bits)
		{
			static constexpr uint64_t deBruijn = 0x03F79D71B4CB0A89ULL;
			static constexpr std::array<uint8_t, 64> index = [] {
				std::array<uint8_t, 64> table{};
				for (int i = 0; i < 64; ++i) table[(deBruijn << i) >> 58] = static_cast<uint8_t>(i);
				return table;
			}();

			return index[((bits & (0 - bits)) * deBruijn) >> 58];
		}

		/// <summary>
		/// Codes one row against the row above it, using the T.6 names:
		/// a0 is the current position, a1 and a2 the next changes in this row, b1 and b2 the next changes above.
		/// The writer is passed by value so it lives in registers. Behind a reference, every byte stored could alias it.
		/// </summary>
		static BitWriter EncodeRow(BitWriter writer, const int* a, const int* b, const int width)
		{
			int a0 = -1;		// An imaginary white pixel just before the row
			bool black = false;	// The color at a0
			size_t i = 0;		// a1 = a[i]
			size_t j = 0;		// The first change above, right of a0

			while (a0 < width)
			{
				// b1 is the first change above, right of a0, to the opposite color of a0
				while (b[j] <= a0) ++j;
				const size_t k = j + ((j & 1) != (size_t)black);

				const int a1 = a[i], b1 = b[k], b2 = b[k + 1];

				if (b2 < a1)
				{
					// Pass: the run above ends before this one does
					writer.Put(CCITT::Pass);
					a0 = b2;
				}
				else if (a1 - b1 >= -3 && a1 - b1 <= 3)
				{
					// Vertical: this change is within 3 pixels of the one above
					writer.Put(CCITT::Vertical[a1 - b1 + 3]);
					a0 = a1;
					black = !black;
					i += 1;
				}
				else
				{
					// Horizontal: code the next two runs by their lengths
					const int a2 = a[i + 1];

					writer.Put(CCITT::Horizontal);
					PutRun(writer, a1 - (std::max)(a0, 0), black);
					PutRun(writer, a2 - a1, !black);

					a0 = a2;
					i += 2;
				}
			}

			return writer;
		}

		/// <summary>
		/// Writes a run length as optional makeup codes, in multiples of 64, followed by a terminating code.
		/// </summary>
		static void PutRun(BitWriter& writer, int run, const bool black)
		{
			const CCITT::Code* terminating = black ? CCITT::BlackTerminating : CCITT::WhiteTerminating;
			const CCITT::Code* makeup = black ? CCITT::BlackMakeup : CCITT::WhiteMakeup;

			// The longest makeup code is 2560, repeated as needed
			for (; run >= 2560 + 64; run -= 2560) writer.Put(CCITT::ExtendedMakeup[12]);

			if (run >= 64)
			{
				const int multiple = run / 64;
				writer.Put(multiple <= 27 ? makeup[multiple - 1] : CCITT::ExtendedMakeup[multiple - 28]);
				run %= 64;
			}

			writer.Put(terminating[run]);
		}
	};
}


#endif // TIFF_HPP
