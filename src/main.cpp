#include <QCoreApplication>
#include <QCommandLineParser>
#include <QImage>
#include <QtCore>

#include <iostream>
#include <sstream>
#include <vector>
#include "utils/ini_utils.h"
#include "utils/sceneparser.h"
#include "raytracer/raytracer.h"
#include "raytracer/raytracescene.h"

namespace {
std::vector<float> parseFloatList(const QString &value) {
    std::vector<float> result;
    const QStringList parts = value.split(QRegularExpression("[,\\s]+"), Qt::SkipEmptyParts);
    for (const QString &part : parts) {
        bool ok = false;
        const float number = part.toFloat(&ok);
        if (!ok) return {};
        result.push_back(number);
    }
    return result;
}
}

int main(int argc, char *argv[])
{
    QCoreApplication a(argc, argv);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addPositionalArgument("config", "Path of the config file.");
    parser.process(a);

    auto positionalArgs = parser.positionalArguments();
    if (positionalArgs.size() != 1) {
        std::cerr << "Not enough arguments. Please provide a path to a config file (.ini) as a command-line argument." << std::endl;
        a.exit(1);
        return 1;
    }

    QSettings settings( positionalArgs[0], QSettings::IniFormat );
    QString iScenePath = settings.value("IO/scene").toString();
    QString oImagePath = settings.value("IO/output").toString();

    RenderData metaData;
    bool success = SceneParser::parse(iScenePath.toStdString(), metaData);

    if (!success) {
        std::cerr << "Error loading scene: \"" << iScenePath.toStdString() << "\"" << std::endl;
        a.exit(1);
        return 1;
    }

    // Raytracing-relevant code starts here

    int width = settings.value("Canvas/width").toInt();
    int height = settings.value("Canvas/height").toInt();

    // Extracting data pointer from Qt's image API
    QImage image = QImage(width, height, QImage::Format_RGBX8888);
    image.fill(Qt::black);
    RGBA *data = reinterpret_cast<RGBA *>(image.bits());

    // Setting up the raytracer
    RayTracer::Config rtConfig{};
    rtConfig.enableShadow        = settings.value("Feature/shadows").toBool();
    rtConfig.enableReflection    = settings.value("Feature/reflect").toBool();
    rtConfig.enableRefraction    = settings.value("Feature/refract").toBool();

    rtConfig.enableTextureMap = settings.value("Feature/texture").toBool();
    rtConfig.enableNormalMapping = settings.value("Feature/normal-mapping").toBool();

    if (rtConfig.enableTextureMap || rtConfig.enableNormalMapping)
        rtConfig.textureFilterType = IniUtils::textureFilterTypeFromString(settings.value("Feature/texture-filter").toString());

    rtConfig.enableParallelism   = settings.value("Feature/parallel").toBool();

    rtConfig.enableSuperSample   = settings.value("Feature/super-sample").toBool();
    if (settings.contains("Settings/samples-per-pixel"))
        rtConfig.samplesPerPixel = settings.value("Settings/samples-per-pixel").toInt();
    if (settings.contains("Settings/super-sampler-pattern"))
        rtConfig.superSamplerPattern = IniUtils::superSamplerPatternFromString(settings.value("Settings/super-sampler-pattern").toString());

    rtConfig.enableAcceleration  = settings.value("Feature/acceleration").toBool();
    rtConfig.enableDepthOfField  = settings.value("Feature/depthoffield").toBool();
    rtConfig.maxRecursiveDepth   = settings.value("Settings/maximum-recursive-depth").toInt();
    rtConfig.onlyRenderNormals   = settings.value("Settings/only-render-normals").toBool();

    rtConfig.enableMipMapping = settings.value("Feature/mipmapping").toBool();
    rtConfig.mipDebugColors = settings.value("Feature/mip-debug-colors").toBool();
    rtConfig.enableRayDifferentials = settings.value("Feature/ray-differentials").toBool();
    rtConfig.enableAmbientOcclusion = settings.value("Feature/ambient-occlusion").toBool();
    rtConfig.enableReflectionAO = settings.value("Feature/reflection-ambient-occlusion").toBool();
    if (settings.contains("Settings/ao-samples-per-side"))
        rtConfig.aoSamplesPerSide = settings.value("Settings/ao-samples-per-side").toInt();
    if (settings.contains("Settings/time"))
        rtConfig.time = settings.value("Settings/time").toFloat();
    rtConfig.enableEnvironmentBackground = settings.value("Feature/environment-background").toBool();
    rtConfig.enableEnvironmentDiffuse = settings.value("Feature/environment-diffuse").toBool();
    rtConfig.enableToneMapping = settings.value("Feature/hdr-tone-mapping").toBool();
    rtConfig.exposure = settings.value("Settings/hdr-exposure", 1.0).toFloat();
    rtConfig.arForeground = settings.value("Feature/ar-foreground").toBool();

    CameraOverride cameraOverride;
    if (settings.value("Feature/calibrated-camera").toBool()) {
        cameraOverride.enabled = true;
        cameraOverride.fx = settings.value("Settings/camera-fx").toFloat();
        cameraOverride.fy = settings.value("Settings/camera-fy").toFloat();
        cameraOverride.cx = settings.value("Settings/camera-cx").toFloat();
        cameraOverride.cy = settings.value("Settings/camera-cy").toFloat();
        cameraOverride.width = width;
        cameraOverride.height = height;
        const std::vector<float> values = parseFloatList(settings.value("Settings/camera-world-matrix").toString());
        if (values.size() != 16 || cameraOverride.fx <= 0.f || cameraOverride.fy <= 0.f) {
            std::cerr << "Error: invalid calibrated camera settings." << std::endl;
            return 1;
        }
        for (int i = 0; i < 16; ++i) cameraOverride.cameraToWorld[i / 4][i % 4] = values[i];
    }

    EnvironmentMapConfig environmentConfig;
    if (settings.value("Feature/environment-mapping").toBool()) {
        environmentConfig.filename = settings.value("Settings/environment-hdr-path").toString().toStdString();
        environmentConfig.rotationDegrees = settings.value("Settings/environment-rotation", 0.0).toFloat();
        environmentConfig.intensity = settings.value("Settings/environment-intensity", 1.0).toFloat();
        environmentConfig.irradianceWidth = settings.value("Settings/irradiance-width", 32).toInt();
        environmentConfig.irradianceHeight = settings.value("Settings/irradiance-height", 16).toInt();
    }

    rtConfig.enableVolume = settings.value("Feature/volume").toBool();
    if (settings.contains("Settings/fog-density"))      rtConfig.fog.density = settings.value("Settings/fog-density").toFloat();
    if (settings.contains("Settings/fog-density-freq")) rtConfig.fog.densityFreq = settings.value("Settings/fog-density-freq").toFloat();
    if (settings.contains("Settings/fog-g"))            rtConfig.fog.g = settings.value("Settings/fog-g").toFloat();
    if (settings.contains("Settings/fog-sigma-a"))      rtConfig.fog.sigmaA = settings.value("Settings/fog-sigma-a").toFloat();
    if (settings.contains("Settings/fog-sigma-s"))      rtConfig.fog.sigmaS = settings.value("Settings/fog-sigma-s").toFloat();
    if (settings.contains("Settings/fog-radius"))       rtConfig.fog.radius = settings.value("Settings/fog-radius").toFloat();
    if (settings.contains("Settings/fog-center-x"))     rtConfig.fog.center.x = settings.value("Settings/fog-center-x").toFloat();
    if (settings.contains("Settings/fog-center-y"))     rtConfig.fog.center.y = settings.value("Settings/fog-center-y").toFloat();
    if (settings.contains("Settings/fog-center-z"))     rtConfig.fog.center.z = settings.value("Settings/fog-center-z").toFloat();

    if (settings.contains("Settings/terrain-octaves"))   rtConfig.terrain.octaves = settings.value("Settings/terrain-octaves").toInt();
    if (settings.contains("Settings/terrain-frequency")) rtConfig.terrain.frequency = settings.value("Settings/terrain-frequency").toFloat();
    if (settings.contains("Settings/terrain-amplitude")) rtConfig.terrain.amplitude = settings.value("Settings/terrain-amplitude").toFloat();
    if (settings.contains("Settings/terrain-seed"))      rtConfig.terrain.seed = settings.value("Settings/terrain-seed").toInt();
    if (settings.contains("Settings/terrain-steps"))     rtConfig.terrain.steps = settings.value("Settings/terrain-steps").toInt();
    if (settings.contains("Settings/terrain-eps"))       rtConfig.terrain.eps = settings.value("Settings/terrain-eps").toFloat();

    if (rtConfig.textureFilterType == TextureFilterType::Trilinear && !rtConfig.enableMipMapping) {
        std::cerr << "Error: Trilinear filtering requires mip-mapping." << std::endl;
        a.exit(1);
        return 1;
    }

    RayTracer raytracer{ rtConfig };

    RayTraceScene rtScene{ width, height, metaData, rtConfig.enableAcceleration,
                           rtConfig.enableTextureMap, rtConfig.enableMipMapping, rtConfig.enableNormalMapping,
                           environmentConfig, cameraOverride, rtConfig.terrain };

    // Note that we're passing `data` as a pointer (to its first element)
    // Recall from Lab 1 that you can access its elements like this: `data[i]`
    QImage maskImage;
    std::uint8_t *maskData = nullptr;
    if (rtConfig.arForeground) {
        maskImage = QImage(width, height, QImage::Format_Grayscale8);
        maskImage.fill(0);
        maskData = maskImage.bits();
    }
    raytracer.render(data, rtScene, maskData);

    // Saving the image
    success = image.save(oImagePath);
    if (!success) {
        success = image.save(oImagePath, "PNG");
    }
    if (success) {
        std::cout << "Saved rendered image to \"" << oImagePath.toStdString() << "\"" << std::endl;
    } else {
        std::cerr << "Error: failed to save image to \"" << oImagePath.toStdString() << "\"" << std::endl;
    }
    if (rtConfig.arForeground) {
        const QString maskPath = settings.value("IO/mask", oImagePath + ".mask.png").toString();
        if (!maskImage.save(maskPath)) {
            std::cerr << "Error: failed to save AR mask to \"" << maskPath.toStdString() << "\"" << std::endl;
            return 1;
        }
    }

    a.exit();
    return 0;
}
