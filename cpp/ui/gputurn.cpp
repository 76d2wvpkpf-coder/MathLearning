#include "gputurn.h"
#include "writing.h"

#include <QElapsedTimer>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLWidget>
#include <QSurfaceFormat>
#include <QTimer>
#include <vector>
#include <algorithm>
#include <cmath>
#include <memory>

namespace app {
namespace {

constexpr double duration = 850;  // ms

const char* vertex = R"(
attribute vec2 corner;
uniform vec2 size;
varying vec2 pos;
void main() {
    pos = vec2(corner.x * .5 + .5, .5 - corner.y * .5) * size;
    gl_Position = vec4(corner, 0.0, 1.0);
}
)";

// A folha dá a volta a um cilindro de raio r; a dobra é a reta x = top + lean*y. Para cada ponto
// do ecrã pergunta-se que ponto do papel lá está: s é a distância do papel à dobra.
const char* fragment = R"(
#ifdef GL_ES
precision highp float;
#endif
uniform sampler2D before;
uniform vec2 size;
uniform vec4 page;       // x, y, largura, altura
uniform vec4 curl;       // top, lean, r, progresso
uniform vec3 card;
uniform float night;
varying vec2 pos;

const float pi = 3.14159265;

vec3 paper(vec2 at) { return texture2D(before, (page.xy + at) / size).rgb; }

void main() {
    vec2 q = pos - page.xy;
    float w = page.z, h = page.w;
    if (q.x < 0.0 || q.y < 3.0 || q.x > w - 3.0 || q.y > h - 3.0) { gl_FragColor = vec4(0.0); return; }
    float top = curl.x, lean = curl.y, r = curl.z, e = curl.w;
    float fold = top + lean * q.y;
    float u = q.x - fold;
    float length = w - fold;   // o papel que já passou a dobra

    float s = -1.0;            // ponto do papel que se vê aqui
    bool back = false;
    bool flatTip = false;
    if (u <= 0.0 && pi * r - u <= length) { s = pi * r - u; back = true; flatTip = true; }
    else if (u > 0.0 && u < r && r * (pi - asin(u / r)) <= length) { s = r * (pi - asin(u / r)); back = true; }
    else if (u > 0.0 && u < r && r * asin(u / r) <= length) { s = r * asin(u / r); }

    if (s < 0.0 && u > 0.0) {   // já se vê a página de baixo: só a sombra do rolo
        float edge = fold + r * sin(min(pi / 2.0, max(0.0, length) / r));
        float d = (q.x - edge) / (2.2 * r);
        float fade = min(1.0, (1.0 - e) * 4.0);
        float a = (d >= 0.0 && d < 1.0) ? (80.0 / 255.0) * fade * (1.0 - d) : 0.0;
        gl_FragColor = vec4(0.0, 0.0, 0.0, a);
        return;
    }

    vec3 colour;
    if (s < 0.0) {              // ainda deitada
        colour = paper(q);
        float tip = fold - max(0.0, length - pi * r);
        float d = (q.x - (tip - r)) / r;
        if (length > pi * r && d > 0.0 && d < 1.0) colour *= 1.0 - (56.0 / 255.0) * d;
    } else {
        colour = paper(vec2(fold + s, q.y));
        if (back) {             // o verso: o escrito só transparece
            colour = mix(colour, card, 226.0 / 255.0);
            if (flatTip) colour *= .962;
            float g = (u + .6 * r) / (1.6 * r);
            if (g >= 0.0 && g <= 1.0) {
                float shine = (night > .5 ? 30.0 : 110.0) / 255.0, peak = (night > .5 ? 40.0 : 140.0) / 255.0;
                vec4 light;
                if (g < .45) light = mix(vec4(0.0, 0.0, 0.0, 8.0 / 255.0), vec4(1.0, 1.0, 1.0, shine), g / .45);
                else if (g < .6) light = mix(vec4(1.0, 1.0, 1.0, shine), vec4(1.0, 1.0, 1.0, peak), (g - .45) / .15);
                else if (g < .85) light = mix(vec4(1.0, 1.0, 1.0, peak), vec4(0.0, 0.0, 0.0, 22.0 / 255.0), (g - .6) / .25);
                else light = mix(vec4(0.0, 0.0, 0.0, 22.0 / 255.0), vec4(0.0, 0.0, 0.0, 75.0 / 255.0), (g - .85) / .15);
                colour = mix(colour, light.rgb, light.a);
            }
        } else {                // a metade do rolo que sobe
            colour *= 1.0 - (70.0 / 255.0) * clamp(u / r, 0.0, 1.0);
        }
    }
    gl_FragColor = vec4(colour, 1.0);
}
)";

bool build(QOpenGLShaderProgram& program) {
    if (!program.addShaderFromSourceCode(QOpenGLShader::Vertex, vertex) ||
        !program.addShaderFromSourceCode(QOpenGLShader::Fragment, fragment))
        return false;
    program.bindAttributeLocation("corner", 0);
    return program.link();
}

/// Experimenta uma vez se há OpenGL e se o sombreador compila. ML_SEM_GPU=1 força o desenho antigo.
bool available() {
    static const bool ok = [] {
        if (qEnvironmentVariableIsSet("ML_SEM_GPU")) return false;
        QOffscreenSurface surface;
        surface.create();
        QOpenGLContext context;
        if (!context.create() || !context.makeCurrent(&surface)) return false;
        bool built = false;
        {
            QOpenGLShaderProgram program;
            built = build(program);
        }
        context.doneCurrent();
        return built;
    }();
    return ok;
}

class GpuTurn : public QOpenGLWidget, private QOpenGLFunctions {
public:
    GpuTurn(QWidget* sheet, const QPixmap& before, const QRectF& page, const QColor& card, bool night)
        : QOpenGLWidget(sheet), image_(before.toImage()), page_(page), card_(card), night_(night) {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_AlwaysStackOnTop);  // para se ver a página nova por baixo
        QSurfaceFormat format = QSurfaceFormat::defaultFormat();
        format.setAlphaBufferSize(8);
        setFormat(format);
        setGeometry(sheet->rect());
        // cada quadro pede o seguinte: fica ao ritmo do ecrã (60 ou 120 por segundo)
        connect(this, &QOpenGLWidget::frameSwapped, this, [this] {
            if (clock_.isValid()) {
                const double now = clock_.nsecsElapsed() / 1e6;
                if (last_ >= 0 && now <= duration + 100) gaps_.push_back(now - last_);
                last_ = now;
            }
            if (clock_.isValid() && clock_.elapsed() >= duration) deleteLater();
            else update();
        });
        QTimer::singleShot(int(duration) + 700, this, &QObject::deleteLater);  // se o ecrã não pedir quadros
        show();
        raise();
    }

    ~GpuTurn() override {
        judgeMotion("folha", gaps_);
        if (!context()) return;
        makeCurrent();
        texture_.reset();
        program_.reset();
        doneCurrent();
    }

protected:
    void initializeGL() override {
        initializeOpenGLFunctions();
        program_ = std::make_unique<QOpenGLShaderProgram>();
        if (!build(*program_)) return deleteLater();
        texture_ = std::make_unique<QOpenGLTexture>(image_, QOpenGLTexture::DontGenerateMipMaps);
        texture_->setMinMagFilters(QOpenGLTexture::Linear, QOpenGLTexture::Linear);
        texture_->setWrapMode(QOpenGLTexture::ClampToEdge);
    }

    void paintGL() override {
        glClearColor(0, 0, 0, 0);
        glClear(GL_COLOR_BUFFER_BIT);
        if (!program_ || !texture_) return;
        if (!clock_.isValid()) clock_.start();  // conta a partir do primeiro quadro que se vê
        const double p = std::min(1.0, clock_.elapsed() / duration);
        const double e = (1 - std::cos(M_PI * p)) / 2;
        // as mesmas medidas do desenho antigo (writing.cpp)
        const double w = page_.width(), h = page_.height();
        const double r = std::max(1.0, std::min(90.0, std::max(28.0, w * .09)) * std::min(1.0, e * 6));
        const double tilt = std::min(150.0, w * .16) * std::sin(M_PI * e);
        const double bottom = w - (w + r + 40) * e, top = std::min(w, bottom + tilt);
        const double lean = (bottom - top) / std::max(1.0, h);

        program_->bind();
        texture_->bind(0);
        program_->setUniformValue("before", 0);
        program_->setUniformValue("size", QVector2D(width(), height()));
        program_->setUniformValue("page", QVector4D(page_.x(), page_.y(), w, h));
        program_->setUniformValue("curl", QVector4D(top, lean, r, e));
        program_->setUniformValue("card", QVector3D(card_.redF(), card_.greenF(), card_.blueF()));
        program_->setUniformValue("night", GLfloat(night_ ? 1 : 0));
        static const GLfloat corners[] = {-1, -1, 1, -1, -1, 1, 1, 1};
        program_->enableAttributeArray(0);
        program_->setAttributeArray(0, corners, 2);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        program_->disableAttributeArray(0);
        texture_->release();
        program_->release();
    }

private:
    QImage image_;
    QRectF page_;
    QColor card_;
    bool night_;
    QElapsedTimer clock_;
    std::vector<double> gaps_;
    double last_ = -1;
    std::unique_ptr<QOpenGLShaderProgram> program_;
    std::unique_ptr<QOpenGLTexture> texture_;
};

}  // namespace

void prepareGpu(QWidget* window) {
    if (!available()) return;
    auto* seed = new QOpenGLWidget(window);
    seed->setAttribute(Qt::WA_TransparentForMouseEvents);
    seed->setGeometry(0, 0, 1, 1);
    seed->hide();
}

bool turnPageOnGpu(QWidget* sheet, const QPixmap& before, const QRectF& page, const QColor& card, bool night) {
    if (!available() || before.isNull()) return false;
    new GpuTurn(sheet, before, page, card, night);
    return true;
}

}  // namespace app
