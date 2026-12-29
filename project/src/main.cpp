// External includes
#include "SDL.h"
#include "SDL_surface.h"
#undef main

// Standard includes
#include <algorithm>
#include <chrono>
#include <cmath>
#include <exception>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <string>
#include <vector>
#include <fstream>
#include <locale>
#include <stdexcept>

// Project includes
#include "Timer.h"
#include "Renderer.h"
#include "Scene.h"

#if defined(_DEBUG)
#include "LeakDetector.h"
#endif

using namespace dae;
using Clock = std::chrono::steady_clock;

void PrintStatistics(std::vector<double> samples)
{
    if (samples.empty())
    {
        std::cout << "No completed frames were measured.\n";
        return;
    }

    const double mean =
        std::accumulate(samples.begin(), samples.end(), 0.0) /
        static_cast<double>(samples.size());

    double squaredDifferences = 0.0;
    for (const double value : samples)
    {
        const double difference = value - mean;
        squaredDifferences += difference * difference;
    }

    std::sort(samples.begin(), samples.end());

    const size_t middle = samples.size() / 2;
    const double median = samples.size() % 2 == 0
        ? (samples[middle - 1] + samples[middle]) / 2.0
        : samples[middle];

    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\nBenchmark finished.\n"
        << "Frames: " << samples.size() << '\n'
        << "Mean:   " << mean << " ms\n"
        << "Median: " << median << " ms\n";

    if (samples.size() > 1)
    {
        const double standardDeviation = std::sqrt(
            squaredDifferences / static_cast<double>(samples.size() - 1));

        std::cout << "Sample standard deviation: "
            << standardDeviation << " ms\n";
    }
    else
    {
        std::cout << "Sample standard deviation: unavailable "
            << "(needs at least two frames)\n";
    }
}

void SaveBenchmarkCsv(
    const std::filesystem::path& scenePath,
    const std::vector<double>& samples)
{
    if (samples.empty())
        throw std::runtime_error("No benchmark samples to save.");

    const std::filesystem::path csvPath =
        scenePath.stem().string() + "_PPGA.csv";

    const std::string header =
        "repetition,implementation,frame_count,"
        "mean_ms,median_ms,sample_stddev_ms,frame_times_ms";

    const bool hasData =
        std::filesystem::exists(csvPath) &&
        std::filesystem::file_size(csvPath) > 0;

    size_t repetition = 1;

    if (hasData)
    {
        std::ifstream input(csvPath);
        if (!input)
            throw std::runtime_error("Cannot read CSV: " + csvPath.string());

        std::string line;
        std::getline(input, line);

        if (!line.empty() && line.back() == '\r')
            line.pop_back();

        if (line != header)
            throw std::runtime_error("Unexpected CSV header: " + csvPath.string());

        // Each existing row must have the expected repetition number.
        while (std::getline(input, line))
        {
            const std::string expectedPrefix =
                std::to_string(repetition) + ",PPGA,";

            if (line.rfind(expectedPrefix, 0) != 0)
                throw std::runtime_error("Invalid CSV row: " + csvPath.string());

            ++repetition;
        }

        if (input.bad())
            throw std::runtime_error("Error reading CSV: " + csvPath.string());

        // Do not append to an incomplete last line.
        input.clear();
        input.seekg(-1, std::ios::end);
        char lastCharacter{};
        input.get(lastCharacter);
        if (!input || lastCharacter != '\n')
            throw std::runtime_error("Incomplete CSV line: " + csvPath.string());
    }

    const double mean =
        std::accumulate(samples.begin(), samples.end(), 0.0) /
        static_cast<double>(samples.size());

    double squaredDifferences = 0.0;
    for (double value : samples)
    {
        const double difference = value - mean;
        squaredDifferences += difference * difference;
    }

    std::vector<double> sorted = samples;
    std::sort(sorted.begin(), sorted.end());

    const size_t middle = sorted.size() / 2;
    const double median = sorted.size() % 2 == 0
        ? (sorted[middle - 1] + sorted[middle]) / 2.0
        : sorted[middle];

    std::ofstream output(csvPath, std::ios::app);
    if (!output)
        throw std::runtime_error("Cannot open CSV: " + csvPath.string());

    output.imbue(std::locale::classic());

    if (!hasData)
        output << header << '\n';

    output << std::setprecision(17)
        << repetition << ",PPGA,"
        << samples.size() << ','
        << mean << ','
        << median << ',';

    if (samples.size() > 1)
    {
        const double standardDeviation = std::sqrt(
            squaredDifferences / static_cast<double>(samples.size() - 1));
        output << standardDeviation;
    }

    output << ",\"";
    for (size_t i = 0; i < samples.size(); ++i)
    {
        if (i != 0)
            output << ';';
        output << samples[i];
    }
    output << "\"\n";

    output.close();
    if (!output)
        throw std::runtime_error("Error writing CSV: " + csvPath.string());

    std::cout << "Saved repetition " << repetition
        << " to " << csvPath.string() << '\n';
}

int main(int argc, char* args[])
{
    (void)argc;
    (void)args;

#if defined(_DEBUG)
    LeakDetector detector{};
#endif

    std::cout << "Scene filename in resources: ";

    std::string sceneName;
    if (!std::getline(std::cin, sceneName) || sceneName.empty())
    {
        std::cerr << "No scene filename provided.\n";
        return 1;
    }

    std::unique_ptr<char, decltype(&SDL_free)> basePath(
        SDL_GetBasePath(), &SDL_free);

    if (!basePath)
    {
        std::cerr << "Cannot find executable directory: "
            << SDL_GetError() << '\n';
        return 1;
    }

    std::filesystem::path scenePath(sceneName + ".json");
    if (scenePath.is_relative())
        scenePath = std::filesystem::path(basePath.get())
        / "resources"
        / scenePath;

    std::unique_ptr<Scene_File> scene;
    try
    {
        scene = std::make_unique<Scene_File>(scenePath.string());
        scene->Initialize();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Scene failed to load: " << error.what() << '\n';
        return 1;
    }

    const Camera benchmarkCamera = scene->GetCamera();

    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << '\n';
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "RayTracer - Mathis Pfaff",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        640, 480, 0);

    if (!window)
    {
        std::cerr << "Window creation failed: " << SDL_GetError() << '\n';
        SDL_Quit();
        return 1;
    }

    if (!SDL_GetWindowSurface(window))
    {
        std::cerr << "Window surface creation failed: "
            << SDL_GetError() << '\n';
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    {
        Timer timer;
        Renderer renderer(window);

        timer.Reset();

        bool running = true;
        bool benchmarking = false;
        bool takeScreenshot = false;
        int warmupFrames = 0;
        float printTimer = 0.f;

        std::vector<double> frameTimesMs;
        Clock::time_point benchmarkStart{};

        Camera previousCamera = benchmarkCamera;

        std::cout << "Loaded: " << scenePath.string() << '\n'
            << "B: start benchmark | X: save screenshot\n";

        while (running)
        {
            SDL_Event event;
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_QUIT)
                {
                    running = false;
                }
                else if (event.type == SDL_KEYUP)
                {
                    if (event.key.keysym.scancode == SDL_SCANCODE_B &&
                        !benchmarking)
                    {
                        previousCamera = scene->GetCamera();
                        scene->GetCamera() = benchmarkCamera;
                        takeScreenshot = false;

                        benchmarking = true;
                        warmupFrames = 0;
                        frameTimesMs.clear();

                        std::cout << "Warming up for five frames...\n";
                    }
                    else if (event.key.keysym.scancode == SDL_SCANCODE_X &&
                        !benchmarking)
                    {
                        takeScreenshot = true;
                    }
                }
            }

            if (!running)
                break;

            timer.Update();

            if (!benchmarking)
            {
                scene->Update(&timer);
                renderer.Render(scene.get());

                printTimer += timer.GetElapsed();
                if (printTimer >= 1.f)
                {
                    printTimer = 0.f;
                    std::cout << "dFPS: " << timer.GetdFPS() << '\n';
                }
            }
            else
            {
                int mouseX, mouseY;
                SDL_GetRelativeMouseState(&mouseX, &mouseY);

                if (warmupFrames < 5)
                {
                    renderer.Render(scene.get(), false);
                    ++warmupFrames;

                    if (warmupFrames == 5)
                    {
                        benchmarkStart = Clock::now();
                        std::cout << "Benchmarking for 20 seconds...\n";
                    }
                }
                else
                {
                    const auto frameStart = Clock::now();
                    renderer.Render(scene.get(), false);
                    const auto frameEnd = Clock::now();

                    frameTimesMs.push_back(
                        std::chrono::duration<double, std::milli>(
                            frameEnd - frameStart).count());

                    if (frameEnd - benchmarkStart >= std::chrono::seconds(20))
                    {
                        SDL_GetRelativeMouseState(&mouseX, &mouseY);

                        scene->GetCamera() = previousCamera;
                        benchmarking = false;
                        printTimer = 0.f;

                        PrintStatistics(frameTimesMs);

                        try
                        {
                            SaveBenchmarkCsv(scenePath, frameTimesMs);
                        }
                        catch (const std::exception& error)
                        {
                            std::cerr << "Benchmark was not saved: "
                                << error.what() << '\n';
                        }
                    }
                }
            }

            if (takeScreenshot && !benchmarking)
            {
                if (renderer.SaveBufferToImage(sceneName))
                    std::cerr << "Screenshot failed: " << SDL_GetError() << '\n';
                else
                    std::cout << "Screenshot saved.\n";

                takeScreenshot = false;
            }
        }

        timer.Stop();
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}