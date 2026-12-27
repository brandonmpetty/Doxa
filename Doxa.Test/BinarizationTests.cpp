#include "pch.h"
#include "TestUtilities.hpp"
#include "ImageFixture.hpp"


namespace Doxa::UnitTests
{
	class BinarizationTests : public ImageFixture {};

	TEST_F(BinarizationTests, BinarizationSauvolaTest)
	{
		const Parameters parameters({ {"window", 27}, {"k", 0.10} });

		Image imageSauvola = Sauvola::ToBinaryImage(image, parameters);

		Image imageSauvola2(image);
		Sauvola::UpdateToBinary(imageSauvola2, parameters);

		TestUtilities::AssertImages(imageSauvola, imageSauvola2);
		TestUtilities::AssertImageFile(imageSauvola, projFolder + "2JohnC1V3-Sauvola.pbm");
	}

	TEST_F(BinarizationTests, BinarizationNiblackTest)
	{
		const Parameters parameters({ { "window", 223 }, { "k", -0.61 } });

		Image imageNiblack = Niblack::ToBinaryImage(image, parameters);

		Image imageNiblack2(image);
		Niblack::UpdateToBinary(imageNiblack2, parameters);

		TestUtilities::AssertImages(imageNiblack, imageNiblack2);
		TestUtilities::AssertImageFile(imageNiblack, projFolder + "2JohnC1V3-Niblack.pbm");
	}

	TEST_F(BinarizationTests, BinarizationWolfTest)
	{
		const Parameters parameters({ { "window", 21 }, { "k", 0.18 } });

		Image imageWolf = Wolf::ToBinaryImage(image, parameters);

		Image imageWolf2(image);
		Wolf::UpdateToBinary(imageWolf2, parameters);

		TestUtilities::AssertImages(imageWolf, imageWolf2);
		TestUtilities::AssertImageFile(imageWolf, projFolder + "2JohnC1V3-Wolf.pbm");
	}

	TEST_F(BinarizationTests, BinarizationNICKTest)
	{
		const Parameters parameters({ { "window", 45 }, { "k", -0.10 } });

		Image imageNICK = Nick::ToBinaryImage(image, parameters);

		Image imageNICK2(image);
		Nick::UpdateToBinary(imageNICK2, parameters);

		TestUtilities::AssertImages(imageNICK, imageNICK2);
		TestUtilities::AssertImageFile(imageNICK, projFolder + "2JohnC1V3-NICK.pbm");
	}

	TEST_F(BinarizationTests, BinarizationBernsenTest)
	{
		const Parameters parameters({ { "window", 61 }, { "threshold", 150 }, {"contrast-limit", 25} });

		Image imageBernsen = Bernsen::ToBinaryImage(image, parameters);

		Image imageBernsen2(image);
		Bernsen::UpdateToBinary(imageBernsen2, parameters);

		TestUtilities::AssertImages(imageBernsen, imageBernsen2);
		TestUtilities::AssertImageFile(imageBernsen, projFolder + "2JohnC1V3-Bensen.pbm");
	}

	TEST_F(BinarizationTests, BinarizationTRSinghTest)
	{
		const Parameters parameters({ { "window", 27 }, { "k", 0.1 } });

		Image imageTRSingh = TRSingh::ToBinaryImage(image, parameters);

		Image imageTRSingh2(image);
		TRSingh::UpdateToBinary(imageTRSingh2, parameters);

		TestUtilities::AssertImages(imageTRSingh, imageTRSingh2);
		TestUtilities::AssertImageFile(imageTRSingh, projFolder + "2JohnC1V3-TRSingh.pbm");
	}

	TEST_F(BinarizationTests, BinarizationWANTest)
	{
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		Image imageWAN = Wan::ToBinaryImage(image, parameters);

		Image imageWAN2(image);
		Wan::UpdateToBinary(imageWAN2, parameters);

		TestUtilities::AssertImages(imageWAN, imageWAN2);
		TestUtilities::AssertImageFile(imageWAN, projFolder + "2JohnC1V3-WAN.pbm");
	}

	TEST_F(BinarizationTests, BinarizationGatosTest)
	{
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		Image imageGatos = Gatos::ToBinaryImage(image, parameters);

		Image imageGatos2(image);
		Gatos::UpdateToBinary(imageGatos2, parameters);

		TestUtilities::AssertImages(imageGatos, imageGatos2);
		TestUtilities::AssertImageFile(imageGatos, projFolder + "2JohnC1V3-Gatos.pbm");
	}

	TEST_F(BinarizationTests, BinarizationSuTest)
	{
		Image imageSu = Su::ToBinaryImage(image);

		// Ensure the auto parameters are understood
		Image contrastImage(image.width, image.height);
		ContrastImage::GenerateContrastImage(contrastImage, image);
		std::cout << "Stroke: " << ContrastImage::EstimateStrokeWidth(image) << std::endl;

		Image imageSu2(image);
		Su::UpdateToBinary(imageSu2);

		TestUtilities::AssertImages(imageSu, imageSu2);
		TestUtilities::AssertImageFile(imageSu, projFolder + "2JohnC1V3-Su.pbm");
	}

	TEST_F(BinarizationTests, BinarizationISauvola)
	{
		const Parameters parameters({ {"window", 15}, {"k", 0.01} });

		Image imageISauvola = ISauvola::ToBinaryImage(image, parameters);

		Image imageISauvola2(image);
		ISauvola::UpdateToBinary(imageISauvola2, parameters);

		TestUtilities::AssertImages(imageISauvola, imageISauvola2);
		TestUtilities::AssertImageFile(imageISauvola, projFolder + "2JohnC1V3-ISauvola.pbm");
	}

	TEST_F(BinarizationTests, BinarizationOtsuTest)
	{
		Image imageOtsu = Otsu::ToBinaryImage(image);

		Image imageOtsu2(image);
		Otsu::UpdateToBinary(imageOtsu2);

		TestUtilities::AssertImages(imageOtsu, imageOtsu2);
		TestUtilities::AssertImageFile(imageOtsu, projFolder + "2JohnC1V3-Otsu.pbm");
	}

	TEST_F(BinarizationTests, BinarizationAdOtsuTest)
	{
		// AdOtsu
		Parameters param({ {"distance", 0} }); // Disable Grid Optimization
		Image imageAdOtsu = AdOtsu::ToBinaryImage(image, param);
		TestUtilities::AssertImageFile(imageAdOtsu, projFolder + "2JohnC1V3-AdOtsu.pbm");
	}

	TEST_F(BinarizationTests, BinarizationAdOtsuGTest)
	{
		// AdOtsu /w Grid Optimization
		Image imageAdOtsuG = AdOtsu::ToBinaryImage(image);

		Image imageAdOtsuG2(image);
		AdOtsu::UpdateToBinary(imageAdOtsuG2);

		TestUtilities::AssertImages(imageAdOtsuG, imageAdOtsuG2);
		TestUtilities::AssertImageFile(imageAdOtsuG, projFolder + "2JohnC1V3-AdOtsuG.pbm");
	}

	TEST_F(BinarizationTests, BinarizationAdOtsuMSTest)
	{
		// AdOtsu /w Multi-Scale
		Parameters param({ {"distance", 0} }); // Disable Grid Optimization
		Image imageAdOtsuMS = AdOtsuMS::ToBinaryImage(image, param);
		TestUtilities::AssertImageFile(imageAdOtsuMS, projFolder + "2JohnC1V3-AdOtsuMS.pbm");
	}

	TEST_F(BinarizationTests, BinarizationAdOtsuMSGTest)
	{
		// AdOtsu /w Multi-Scale Grid
		Image imageAdOtsuMSG = AdOtsuMS::ToBinaryImage(image);
		TestUtilities::AssertImageFile(imageAdOtsuMSG, projFolder + "2JohnC1V3-AdOtsuMSG.pbm");
	}

	TEST_F(BinarizationTests, BinarizationPhansalkarTest)
	{
		const Parameters parameters({ {"window", 27}, {"k", 0.10} });

		Image imagePhansalkar = Phansalkar::ToBinaryImage(image, parameters);

		Image imagePhansalkar2(image);
		Phansalkar::UpdateToBinary(imagePhansalkar2, parameters);

		TestUtilities::AssertImages(imagePhansalkar, imagePhansalkar2);
		TestUtilities::AssertImageFile(imagePhansalkar, projFolder + "2JohnC1V3-Phansalkar.pbm");
	}

	TEST_F(BinarizationTests, BinarizationWellner)
	{
		const Parameters parameters({ {"t", 15} }); // Param's `s` is defaulted and optimized

		Image imageWellner = Wellner::ToBinaryImage(image, parameters);

		Image imageWellner2(image);
		Wellner::UpdateToBinary(imageWellner2, parameters);

		TestUtilities::AssertImages(imageWellner, imageWellner2);
		TestUtilities::AssertImageFile(imageWellner, projFolder + "2JohnC1V3-Wellner.pbm");
	}

	TEST_F(BinarizationTests, BinarizationBradleyTest)
	{
		const Parameters parameters({ { "window", 75 }, { "t", 15 } });

		Image imageBradley = Bradley::ToBinaryImage(image, parameters);

		Image imageBradley2(image);
		Bradley::UpdateToBinary(imageBradley2, parameters);

		TestUtilities::AssertImages(imageBradley, imageBradley2);
		TestUtilities::AssertImageFile(imageBradley, projFolder + "2JohnC1V3-Bradley.pbm");
	}

	TEST_F(BinarizationTests, BinarizationFengTest)
	{
		const Parameters parameters({
			{ "window", 25 },
			{ "alpha1", 0.12 }, { "k1", 0.025 }, { "k2", 0.2 }, { "gamma", 2.0 }
		});

		Image imageFeng = Feng::ToBinaryImage(image, parameters);

		Image imageFeng2(image);
		Feng::UpdateToBinary(imageFeng2, parameters);

		TestUtilities::AssertImages(imageFeng, imageFeng2);
		TestUtilities::AssertImageFile(imageFeng, projFolder + "2JohnC1V3-Feng.pbm");
	}

	TEST_F(BinarizationTests, BinarizationXDoGTest)
	{
		const Parameters parameters({
			{ "sigma", 1.0 }, { "k", 1.8 }, { "p", 35.0 },
			{ "epsilon", 0.20 }, { "phi", 10.0 }
		});

		Image imageXDoG = XDoG::ToBinaryImage(image, parameters);

		Image imageXDoG2(image);
		XDoG::UpdateToBinary(imageXDoG2, parameters);

		TestUtilities::AssertImages(imageXDoG, imageXDoG2);
		TestUtilities::AssertImageFile(imageXDoG, projFolder + "2JohnC1V3-XDoG.pbm");
	}

	TEST_F(BinarizationTests, BinarizationZigZagTest)
	{
		const Parameters parameters({ { "window", 21 }, { "weight", 0.9 } });

		Image imageZigZag = ZigZag::ToBinaryImage(image, parameters);

		Image imageZigZag2(image);
		ZigZag::UpdateToBinary(imageZigZag2, parameters);

		TestUtilities::AssertImages(imageZigZag, imageZigZag2);
		TestUtilities::AssertImageFile(imageZigZag, projFolder + "2JohnC1V3-ZigZag.pbm");
	}

	TEST_F(BinarizationTests, BinarizationBatainehTest)
	{
		Image imageBataineh = Bataineh::ToBinaryImage(image);

		Image imageBataineh2(image);
		Bataineh::UpdateToBinary(imageBataineh2);

		TestUtilities::AssertImages(imageBataineh, imageBataineh2);
		TestUtilities::AssertImageFile(imageBataineh, projFolder + "2JohnC1V3-Bataineh.pbm");
	}
}
