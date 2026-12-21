#include "pch.h"
#include "TestUtilities.hpp"


namespace Doxa::UnitTests
{
	// Exposes protected members for Unit Testing
	class TIFFTestharness : public TIFF
	{
	public:
		TIFFTestharness() :TIFF() {}

		using TIFF::WriteG4;
		using TIFF::EncodeG4;
	};

	class TIFFTests : public ::testing::Test
	{
	protected:
		static std::vector<uint8_t> ReadFile(const std::string& filePath)
		{
			std::ifstream file(filePath, std::ios::binary);
			return std::vector<uint8_t>((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		}

		static uint32_t Read32(const std::vector<uint8_t>& bytes, size_t offset)
		{
			return bytes[offset] | (bytes[offset + 1] << 8) | (bytes[offset + 2] << 16) | ((uint32_t)bytes[offset + 3] << 24);
		}
	};

	TEST_F(TIFFTests, TIFFEncodeG4WhiteTest)
	{
		// Setup
		Image image(16, 8);
		std::fill(image.data, image.data + image.size, Palette::White);

		// Each row matches the white row above, so it is a single V0 bit, then the end of facsimile block
		const std::vector<uint8_t> expected = { 0xFF, 0x00, 0x10, 0x01 };

		EXPECT_EQ(expected, TIFFTestharness::EncodeG4(image));
	}

	TEST_F(TIFFTests, TIFFEncodeG4LongRunsTest)
	{
		// Setup - Runs past 2560 pixels require repeated makeup codes
		Image image(6000, 4);
		std::fill(image.data, image.data + image.size, Palette::White);

		image.data[5000] = Palette::Black;													// Row 0: one black pixel
		std::fill(image.data + 6000 + 100, image.data + 2 * 6000, Palette::Black);		// Row 1: black from 100 on
		std::fill(image.data + 2 * 6000, image.data + 3 * 6000, Palette::Black);			// Row 2: all black
																							// Row 3: all white
		// Encoded by libtiff
		const std::vector<uint8_t> expected = {
			0x20, 0x3E, 0x03, 0xB3, 0x53, 0xB1, 0x50, 0x1F, 0x01, 0xF0, 0x26, 0x07, 0x26, 0xA0, 0x3E,
			0x03, 0xE0, 0x4D, 0x06, 0x42, 0x03, 0xE0, 0x3E, 0xD2, 0x0B, 0x0D, 0xC0, 0x04, 0x00, 0x40
		};

		EXPECT_EQ(expected, TIFFTestharness::EncodeG4(image));
	}

	TEST_F(TIFFTests, TIFFEncodeG4MatchesLibtiffTest)
	{
		const std::string projFolder = TestUtilities::ProjectFolder();

		// The .g4 files hold the strips libtiff encodes from the same images
		for (const std::string name : { "2JohnC1V3-GroundTruth", "2JohnC1V3-Sauvola" })
		{
			const Image image = PNM::Read(projFolder + name + ".pbm");
			const std::vector<uint8_t> expected = ReadFile(projFolder + name + ".g4");

			EXPECT_EQ(expected, TIFFTestharness::EncodeG4(image)) << name;
		}
	}

	TEST_F(TIFFTests, TIFFWriteG4Test)
	{
		// Setup
		const Image image = PNM::Read(TestUtilities::ProjectFolder() + "2JohnC1V3-GroundTruth.pbm");
		const std::vector<uint8_t> strip = TIFFTestharness::EncodeG4(image);

		// Execute
		TIFFTestharness tiff;
		std::ostringstream stream;
		tiff.WriteG4(stream, image);

		const std::string output = stream.str();
		const std::vector<uint8_t> bytes(output.begin(), output.end());

		// Assert - Little-endian header, pointing to the directory
		ASSERT_GT(bytes.size(), 8u);
		EXPECT_EQ(0, std::memcmp(bytes.data(), "II*\0", 4));
		const uint32_t directory = Read32(bytes, 4);

		// Read the directory: 12 bytes per entry, value in the last 4
		const int entries = bytes[directory] | (bytes[directory + 1] << 8);
		auto value = [&](uint16_t tag) -> uint32_t {
			for (int e = 0; e < entries; ++e)
			{
				const size_t entry = directory + 2 + e * 12;
				if ((bytes[entry] | (bytes[entry + 1] << 8)) == tag) return Read32(bytes, entry + 8);
			}
			return 0;
		};

		EXPECT_EQ((uint32_t)image.width, value(256));
		EXPECT_EQ((uint32_t)image.height, value(257));
		EXPECT_EQ(4u, value(259));	// Group 4
		EXPECT_EQ(0u, value(262));	// WhiteIsZero
		EXPECT_EQ((uint32_t)image.height, value(278));
		EXPECT_EQ((uint32_t)strip.size(), value(279));

		// The strip is the encoded image, ending the file
		const uint32_t offset = value(273);
		ASSERT_EQ(offset + strip.size(), bytes.size());
		EXPECT_TRUE(std::equal(strip.begin(), strip.end(), bytes.begin() + offset));
	}
}
