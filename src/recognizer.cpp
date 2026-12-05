#include "recognizer.h"

#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>
#include <QThread>

#include <onnxruntime_cxx_api.h>

Recognizer::Recognizer() = default;
Recognizer::~Recognizer() = default;

QStringList Recognizer::parseAlphabet(const QByteArray &config) {
    const QString alphabet = QJsonDocument::fromJson(config).object().value("alphabet").toString();
    // Index by code point: the alphabet holds €, → and other characters that
    // take several bytes in UTF-8.
    QStringList characters;
    for (char32_t c : alphabet.toUcs4())
        characters << QString::fromUcs4(&c, 1);
    return characters;
}

QString Recognizer::findModel() {
    const QString fromEnvironment = qEnvironmentVariable("KRITZEL_MODEL");
    if (!fromEnvironment.isEmpty())
        return fromEnvironment;
    const QStringList candidates{
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/kritzel/model.onnx",
        "/usr/share/kritzel/model.onnx",
    };
    for (const auto &path : candidates)
        if (QFileInfo::exists(path))
            return path;
    return candidates.last();
}

bool Recognizer::load(const QString &modelPath, const QByteArray &config) {
    m_session.reset();
    m_alphabet = parseAlphabet(config);
    const QJsonObject object = QJsonDocument::fromJson(config).object();
    m_inputName = object.value("input_name").toString("image").toStdString();
    m_outputName = object.value("output_name").toString("logits").toStdString();
    if (m_alphabet.isEmpty()) {
        m_error = QObject::tr("The model's alphabet is missing.");
        return false;
    }
    if (!QFileInfo::exists(modelPath)) {
        m_error = QObject::tr("Handwriting model not found at %1.").arg(modelPath);
        return false;
    }
    try {
        if (!m_env)
            m_env = std::make_unique<Ort::Env>(ORT_LOGGING_LEVEL_WARNING, "kritzel");
        Ort::SessionOptions options;
        // A handful of threads is plenty for a 10 MB model and leaves the
        // rest of the machine responsive while the user writes.
        options.SetIntraOpNumThreads(qBound(1, QThread::idealThreadCount() / 2, 4));
        options.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);
        m_session = std::make_unique<Ort::Session>(*m_env, modelPath.toLocal8Bit().constData(), options);
    } catch (const Ort::Exception &e) {
        m_error = QObject::tr("Could not load the handwriting model: %1").arg(QString::fromUtf8(e.what()));
        return false;
    }
    m_error.clear();
    return true;
}

QString Recognizer::decode(const float *logits, int steps, int classes, const QStringList &alphabet, int blank) {
    QString text;
    int previous = blank;
    for (int t = 0; t < steps; ++t) {
        const float *row = logits + qsizetype(t) * classes;
        int best = 0;
        for (int c = 1; c < classes; ++c)
            if (row[c] > row[best])
                best = c;
        // Class k stands for alphabet[k - 1]; the blank sits at index 0.
        if (best != blank && best != previous) {
            const int index = best > blank ? best - 1 : best;
            if (index >= 0 && index < alphabet.size())
                text += alphabet.at(index);
        }
        previous = best;
    }
    return text;
}

QString Recognizer::recognize(const QImage &line) const {
    if (!m_session || line.isNull())
        return {};
    const QImage gray = line.convertToFormat(QImage::Format_Grayscale8);
    const int height = gray.height(), width = gray.width();

    std::vector<float> pixels(size_t(height) * width);
    for (int y = 0; y < height; ++y) {
        const uchar *row = gray.constScanLine(y);
        for (int x = 0; x < width; ++x)
            pixels[size_t(y) * width + x] = row[x] / 255.0f;
    }

    try {
        const std::array<int64_t, 4> shape{1, 1, height, width};
        auto memory = Ort::MemoryInfo::CreateCpu(OrtArenaAllocator, OrtMemTypeDefault);
        Ort::Value input = Ort::Value::CreateTensor<float>(memory, pixels.data(), pixels.size(), shape.data(), shape.size());
        const char *inputs[] = {m_inputName.c_str()};
        const char *outputs[] = {m_outputName.c_str()};
        auto result = m_session->Run(Ort::RunOptions{nullptr}, inputs, &input, 1, outputs, 1);
        const auto outputShape = result.front().GetTensorTypeAndShapeInfo().GetShape();
        if (outputShape.size() != 3)
            return {};
        return decode(result.front().GetTensorData<float>(), int(outputShape[1]), int(outputShape[2]), m_alphabet);
    } catch (const Ort::Exception &e) {
        m_error = QString::fromUtf8(e.what());
        return {};
    }
}
