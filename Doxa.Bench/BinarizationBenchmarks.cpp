#include "pch.h"
#include "BenchmarkHarness.hpp"


namespace Doxa::Benchmarks
{
	static Image ReadTestImage()
	{
		return PNM::Read(ResourcesDir() + "2JohnC1V3.ppm", ParameterMap{ {"grayscale", GrayscaleAlgorithms::QT} });
	}

	// --- Global Thresholding ---

	static void BM_Otsu(benchmark::State& state)
	{
		const Image image = ReadTestImage();

		for (auto _ : state) {
			Image result = Otsu::ToBinaryImage(image);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Otsu);

	// --- Local Adaptive Thresholding ---

	static void BM_Niblack(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = Niblack::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Niblack);

	static void BM_Sauvola(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = Sauvola::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Sauvola);

	static void BM_Wolf(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = Wolf::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Wolf);

	static void BM_Nick(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", -0.2 } });

		for (auto _ : state) {
			Image result = Nick::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Nick);

	static void BM_Bernsen(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "threshold", 100 }, { "contrast-limit", 25 } });

		for (auto _ : state) {
			Image result = Bernsen::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Bernsen);

	static void BM_TRSingh(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = TRSingh::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_TRSingh);

	static void BM_Wan(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = Wan::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Wan);

	static void BM_Gatos(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = Gatos::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Gatos);

	static void BM_ISauvola(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = ISauvola::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_ISauvola);

	static void BM_Su(benchmark::State& state)
	{
		const Image image = ReadTestImage();

		for (auto _ : state) {
			Image result = Su::ToBinaryImage(image);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Su);

	static void BM_Bataineh(benchmark::State& state)
	{
		const Image image = ReadTestImage();

		for (auto _ : state) {
			Image result = Bataineh::ToBinaryImage(image);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Bataineh);

	static void BM_Phansalkar(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "k", 0.2 } });

		for (auto _ : state) {
			Image result = Phansalkar::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Phansalkar);

	static void BM_Wellner(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		// Use the algorithm's defaults (window auto-rounded to power-of-two,
		// t = 15) so the bench reflects what naive callers actually get.
		const Parameters parameters({ { "t", 15 } });

		for (auto _ : state) {
			Image result = Wellner::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Wellner);

	static void BM_Bradley(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({ { "window", 75 }, { "t", 15 } });

		for (auto _ : state) {
			Image result = Bradley::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Bradley);

	static void BM_Feng(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({
			{ "window", 25 }, { "secondary-window-multiplier", 3 },
			{ "alpha1", 0.12 }, { "k1", 0.025 }, { "k2", 0.2 }, { "gamma", 2.0 }
		});

		for (auto _ : state) {
			Image result = Feng::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_Feng);

	static void BM_XDoG(benchmark::State& state)
	{
		const Image image = ReadTestImage();
		const Parameters parameters({
			{ "sigma", 0.5 }, { "k", 1.6 }, { "tau", 0.98 },
			{ "epsilon", -0.1 }, { "phi", 200.0 }
		});

		for (auto _ : state) {
			Image result = XDoG::ToBinaryImage(image, parameters);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_XDoG);

	static void BM_ZigZag(benchmark::State& state)
	{
		const Image image = ReadTestImage();

		for (auto _ : state) {
			Image result = ZigZag::ToBinaryImage(image);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_ZigZag);

	static void BM_AdOtsu(benchmark::State& state)
	{
		const Image image = ReadTestImage();

		for (auto _ : state) {
			Image result = AdOtsu::ToBinaryImage(image);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_AdOtsu);

	static void BM_AdOtsuMS(benchmark::State& state)
	{
		const Image image = ReadTestImage();

		for (auto _ : state) {
			Image result = AdOtsuMS::ToBinaryImage(image);
			benchmark::DoNotOptimize(result.data);
		}

		state.SetBytesProcessed(int64_t(state.iterations()) * image.size);
	}
	BENCHMARK(BM_AdOtsuMS);

} // namespace Doxa::Benchmarks
