#pragma once

#include <QImage>
#include <QString>
#include <QStringList>
#include <memory>

namespace Ort {
struct Env;
struct Session;
}

// Reads one line of handwriting with the DE-HTR v2 model: a small CTC
// recognizer for modern German handwriting that runs on the CPU.
class Recognizer {
public:
    Recognizer();
    virtual ~Recognizer();

    // Loads the ONNX model and the alphabet from the model's config.json.
    bool load(const QString &modelPath, const QByteArray &config);
    bool isReady() const { return m_session != nullptr; }
    QString error() const { return m_error; }

    // Expects a 64 px tall grayscale line (Ink::renderLine or
    // Ink::normalizeLine). Safe to call from a worker thread.
    virtual QString recognize(const QImage &line) const;

    // Greedy CTC: the best class per time step, repeats collapsed, blanks
    // dropped. `logits` is laid out as steps x classes.
    static QString decode(const float *logits, int steps, int classes, const QStringList &alphabet, int blank = 0);
    static QStringList parseAlphabet(const QByteArray &config);

    // $KRITZEL_MODEL, then ~/.local/share/kritzel, then /usr/share/kritzel.
    static QString findModel();

private:
    std::unique_ptr<Ort::Env> m_env;
    std::unique_ptr<Ort::Session> m_session;
    QStringList m_alphabet;
    std::string m_inputName = "image";
    std::string m_outputName = "logits";
    mutable QString m_error;
};
