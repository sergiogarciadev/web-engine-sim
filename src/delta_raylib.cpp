#include "../include/delta_raylib.h"

#include <raylib.h>
#include <rlgl.h>

#if defined(__EMSCRIPTEN__)
#include <emscripten/html5.h>
#endif

#if !defined(__EMSCRIPTEN__)
extern "C" {
    int glfwJoystickIsGamepad(int jid);
    const char *glfwGetJoystickGUID(int jid);
    const char *glfwGetJoystickName(int jid);
    const float *glfwGetJoystickAxes(int jid, int *count);
    const unsigned char *glfwGetJoystickButtons(int jid, int *count);
}
#endif

#include <algorithm>
#include <atomic>
#include <cctype>
#include <fstream>
#include <mutex>

namespace {
    Font g_uiFont = { 0 };
    bool g_fontLoaded = false;
    std::atomic<ysAudioSource::Impl *> g_activeAudioSource{ nullptr };
    bool g_scissorActive = false;
    ysRenderTarget *g_lastScissorTarget = nullptr;
    Shader g_triShader = { 0 };
    int g_triMvpLoc = -1;
    int g_triColorLoc = -1;
    bool g_triShaderLoaded = false;
    unsigned int g_sharedVao = 0;
    int g_profDrawCalls = 0;
    int g_profTriangles = 0;
    int g_profTextCalls = 0;
    double g_profDrawMs = 0.0;
    double g_profTextMs = 0.0;

    uint8_t clampByte(float v) {
        if (v <= 0.0f) return 0;
        if (v >= 1.0f) return 255;
        return static_cast<uint8_t>(v * 255.0f + 0.5f);
    }

    Color linearVectorToRaylibColor(const ysVector &c) {
        ysVector srgb = ysColor::linearToSrgb(c);
        return Color{
            clampByte(srgb.x),
            clampByte(srgb.y),
            clampByte(srgb.z),
            clampByte(c.w)
        };
    }

    Color srgbVectorToRaylibColor(const ysVector &c) {
        return Color{
            clampByte(c.x),
            clampByte(c.y),
            clampByte(c.z),
            clampByte(c.w)
        };
    }

    int mapKeyCode(ysKey::Code key) {
        switch (key) {
            case ysKey::Code::A: return KEY_A;
            case ysKey::Code::B: return KEY_B;
            case ysKey::Code::C: return KEY_C;
            case ysKey::Code::D: return KEY_D;
            case ysKey::Code::E: return KEY_E;
            case ysKey::Code::F: return KEY_F;
            case ysKey::Code::G: return KEY_G;
            case ysKey::Code::H: return KEY_H;
            case ysKey::Code::I: return KEY_I;
            case ysKey::Code::J: return KEY_J;
            case ysKey::Code::K: return KEY_K;
            case ysKey::Code::L: return KEY_L;
            case ysKey::Code::M: return KEY_M;
            case ysKey::Code::N: return KEY_N;
            case ysKey::Code::O: return KEY_O;
            case ysKey::Code::P: return KEY_P;
            case ysKey::Code::Q: return KEY_Q;
            case ysKey::Code::R: return KEY_R;
            case ysKey::Code::S: return KEY_S;
            case ysKey::Code::T: return KEY_T;
            case ysKey::Code::U: return KEY_U;
            case ysKey::Code::V: return KEY_V;
            case ysKey::Code::W: return KEY_W;
            case ysKey::Code::X: return KEY_X;
            case ysKey::Code::Y: return KEY_Y;
            case ysKey::Code::Z: return KEY_Z;
            case ysKey::Code::N0: return KEY_ZERO;
            case ysKey::Code::N1: return KEY_ONE;
            case ysKey::Code::N2: return KEY_TWO;
            case ysKey::Code::N3: return KEY_THREE;
            case ysKey::Code::N4: return KEY_FOUR;
            case ysKey::Code::N5: return KEY_FIVE;
            case ysKey::Code::N6: return KEY_SIX;
            case ysKey::Code::N7: return KEY_SEVEN;
            case ysKey::Code::N8: return KEY_EIGHT;
            case ysKey::Code::N9: return KEY_NINE;
            case ysKey::Code::Up: return KEY_UP;
            case ysKey::Code::Down: return KEY_DOWN;
            case ysKey::Code::Left: return KEY_LEFT;
            case ysKey::Code::Right: return KEY_RIGHT;
            case ysKey::Code::Space: return KEY_SPACE;
            case ysKey::Code::Return: return KEY_ENTER;
            case ysKey::Code::Escape: return KEY_ESCAPE;
            case ysKey::Code::Tab: return KEY_TAB;
            case ysKey::Code::Shift: return KEY_LEFT_SHIFT;
            case ysKey::Code::Insert: return KEY_INSERT;
            case ysKey::Code::F1: return KEY_F1;
            case ysKey::Code::F2: return KEY_F2;
            case ysKey::Code::F3: return KEY_F3;
            case ysKey::Code::OEM_Comma: return KEY_COMMA;
            default: return KEY_NULL;
        }
    }

    int mapMouseButton(ysMouse::Button button) {
        switch (button) {
            case ysMouse::Button::Left: return MOUSE_BUTTON_LEFT;
            case ysMouse::Button::Right: return MOUSE_BUTTON_RIGHT;
            case ysMouse::Button::Middle: return MOUSE_BUTTON_MIDDLE;
            default: return MOUSE_BUTTON_LEFT;
        }
    }

    int mapGamepadButton(ysGamepad::Button button) {
        switch (button) {
            case ysGamepad::Button::FaceDown: return GAMEPAD_BUTTON_RIGHT_FACE_DOWN;
            case ysGamepad::Button::FaceRight: return GAMEPAD_BUTTON_RIGHT_FACE_RIGHT;
            case ysGamepad::Button::FaceLeft: return GAMEPAD_BUTTON_RIGHT_FACE_LEFT;
            case ysGamepad::Button::FaceUp: return GAMEPAD_BUTTON_RIGHT_FACE_UP;
            case ysGamepad::Button::LeftBumper: return GAMEPAD_BUTTON_LEFT_TRIGGER_1;
            case ysGamepad::Button::RightBumper: return GAMEPAD_BUTTON_RIGHT_TRIGGER_1;
            case ysGamepad::Button::DpadUp: return GAMEPAD_BUTTON_LEFT_FACE_UP;
            case ysGamepad::Button::DpadDown: return GAMEPAD_BUTTON_LEFT_FACE_DOWN;
            case ysGamepad::Button::DpadLeft: return GAMEPAD_BUTTON_LEFT_FACE_LEFT;
            case ysGamepad::Button::DpadRight: return GAMEPAD_BUTTON_LEFT_FACE_RIGHT;
            case ysGamepad::Button::Start: return GAMEPAD_BUTTON_MIDDLE_RIGHT;
            case ysGamepad::Button::Back: return GAMEPAD_BUTTON_MIDDLE_LEFT;
            default: return GAMEPAD_BUTTON_UNKNOWN;
        }
    }

    int mapGamepadAxis(ysGamepad::Axis axis) {
        switch (axis) {
            case ysGamepad::Axis::LeftX: return GAMEPAD_AXIS_LEFT_X;
            case ysGamepad::Axis::LeftY: return GAMEPAD_AXIS_LEFT_Y;
            case ysGamepad::Axis::RightX: return GAMEPAD_AXIS_RIGHT_X;
            case ysGamepad::Axis::RightY: return GAMEPAD_AXIS_RIGHT_Y;
            case ysGamepad::Axis::LeftTrigger: return GAMEPAD_AXIS_LEFT_TRIGGER;
            case ysGamepad::Axis::RightTrigger: return GAMEPAD_AXIS_RIGHT_TRIGGER;
            default: return GAMEPAD_AXIS_LEFT_X;
        }
    }
}

namespace ysMath {
    ysMatrix MatMult(const ysMatrix &a, const ysMatrix &b) {
        ysMatrix r{};
        for (int i = 0; i < 4; ++i) {
            const float a0 = a.rows[i].x;
            const float a1 = a.rows[i].y;
            const float a2 = a.rows[i].z;
            const float a3 = a.rows[i].w;
            r.rows[i].x = a0 * b.rows[0].x + a1 * b.rows[1].x + a2 * b.rows[2].x + a3 * b.rows[3].x;
            r.rows[i].y = a0 * b.rows[0].y + a1 * b.rows[1].y + a2 * b.rows[2].y + a3 * b.rows[3].y;
            r.rows[i].z = a0 * b.rows[0].z + a1 * b.rows[1].z + a2 * b.rows[2].z + a3 * b.rows[3].z;
            r.rows[i].w = a0 * b.rows[0].w + a1 * b.rows[1].w + a2 * b.rows[2].w + a3 * b.rows[3].w;
        }
        return r;
    }

    ysVector MatMult(const ysMatrix &m, const ysVector &v) {
        return {
            m.rows[0].x * v.x + m.rows[0].y * v.y + m.rows[0].z * v.z + m.rows[0].w * v.w,
            m.rows[1].x * v.x + m.rows[1].y * v.y + m.rows[1].z * v.z + m.rows[1].w * v.w,
            m.rows[2].x * v.x + m.rows[2].y * v.y + m.rows[2].z * v.z + m.rows[2].w * v.w,
            m.rows[3].x * v.x + m.rows[3].y * v.y + m.rows[3].z * v.z + m.rows[3].w * v.w
        };
    }

    ysMatrix TranslationTransform(const ysVector &t) {
        ysMatrix r = Constants::Identity;
        r.rows[0].w = t.x;
        r.rows[1].w = t.y;
        r.rows[2].w = t.z;
        return r;
    }

    ysMatrix ScaleTransform(const ysVector &s) {
        ysMatrix r{};
        r.rows[0] = { s.x, 0.0f, 0.0f, 0.0f };
        r.rows[1] = { 0.0f, s.y, 0.0f, 0.0f };
        r.rows[2] = { 0.0f, 0.0f, s.z, 0.0f };
        r.rows[3] = { 0.0f, 0.0f, 0.0f, 1.0f };
        return r;
    }

    ysMatrix RotationTransform(const ysVector &axis, float angle) {
        ysVector n = Normalize({ axis.x, axis.y, axis.z, 0.0f });
        float c = std::cos(angle);
        float s = std::sin(angle);
        float oc = 1.0f - c;

        ysMatrix r{};
        r.rows[0] = {
            c + n.x * n.x * oc,
            n.x * n.y * oc - n.z * s,
            n.x * n.z * oc + n.y * s,
            0.0f
        };
        r.rows[1] = {
            n.y * n.x * oc + n.z * s,
            c + n.y * n.y * oc,
            n.y * n.z * oc - n.x * s,
            0.0f
        };
        r.rows[2] = {
            n.z * n.x * oc - n.y * s,
            n.z * n.y * oc + n.x * s,
            c + n.z * n.z * oc,
            0.0f
        };
        r.rows[3] = { 0.0f, 0.0f, 0.0f, 1.0f };
        return r;
    }

    ysMatrix OrthographicProjection(float width, float height, float nearPlane, float farPlane) {
        float fRange = 1.0f / (farPlane - nearPlane);
        ysMatrix r{};
        r.rows[0] = { 2.0f / width, 0.0f, 0.0f, 0.0f };
        r.rows[1] = { 0.0f, 2.0f / height, 0.0f, 0.0f };
        r.rows[2] = { 0.0f, 0.0f, 2.0f * fRange, 0.0f };
        r.rows[3] = { 0.0f, 0.0f, -fRange * nearPlane, 1.0f };
        return r;
    }

    ysMatrix CameraTarget(const ysVector &eye, const ysVector &target, const ysVector &up) {
        ysVector r2 = Normalize(Sub({ target.x, target.y, target.z, 0.0f }, { eye.x, eye.y, eye.z, 0.0f }));
        ysVector r0 = Normalize(Cross(r2, { up.x, up.y, up.z, 0.0f }));
        ysVector r1 = Cross(r0, r2);

        ysVector negEye = { -eye.x, -eye.y, -eye.z, 0.0f };
        float d0 = r0.x * negEye.x + r0.y * negEye.y + r0.z * negEye.z;
        float d1 = r1.x * negEye.x + r1.y * negEye.y + r1.z * negEye.z;
        float d2 = r2.x * negEye.x + r2.y * negEye.y + r2.z * negEye.z;

        return {{
            { r0.x, r0.y, r0.z, d0 },
            { r1.x, r1.y, r1.z, d1 },
            { r2.x, r2.y, r2.z, d2 },
            { 0.0f, 0.0f, 0.0f, 1.0f }
        }};
    }
}

namespace ysColor {
    float srgbToLinearChannel(float c) {
        if (c <= 0.04045f) return c / 12.92f;
        return std::pow((c + 0.055f) / 1.055f, 2.4f);
    }

    float linearToSrgbChannel(float c) {
        if (c <= 0.0f) return 0.0f;
        if (c >= 1.0f) return 1.0f;
        if (c <= 0.0031308f) return c * 12.92f;
        return 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f;
    }

    ysVector srgbiToLinear(int r, int g, int b, int a) {
        return {
            srgbToLinearChannel(r / 255.0f),
            srgbToLinearChannel(g / 255.0f),
            srgbToLinearChannel(b / 255.0f),
            a / 255.0f
        };
    }

    ysVector srgbiToLinear(uint32_t hex) {
        int r = (hex >> 16) & 0xFF;
        int g = (hex >> 8) & 0xFF;
        int b = hex & 0xFF;
        return srgbiToLinear(r, g, b, 255);
    }

    ysVector linearToSrgb(const ysVector &c) {
        return {
            linearToSrgbChannel(c.x),
            linearToSrgbChannel(c.y),
            linearToSrgbChannel(c.z),
            c.w
        };
    }
}

void ysWindow::SetWindowStyle(WindowStyle style) {
    if (style == WindowStyle::Fullscreen) {
        if (!IsWindowFullscreen()) ToggleFullscreen();
    } else {
        if (IsWindowFullscreen()) ToggleFullscreen();
    }
}

ysWindow::WindowStyle ysWindow::GetWindowStyle() const {
    return IsWindowFullscreen() ? WindowStyle::Fullscreen : WindowStyle::Windowed;
}

bool ysWindow::IsActive() const {
    return IsWindowFocused();
}

int ysWindow::GetGameWidth() const {
    return ::GetScreenWidth();
}

int ysWindow::GetGameHeight() const {
    return ::GetScreenHeight();
}

void ysDevice::CreateSubRenderTarget(
    ysRenderTarget **target, ysRenderTarget *, int, int, int, int)
{
    *target = new ysRenderTarget();
}

void ysDevice::ResizeRenderTarget(
    ysRenderTarget *target, float width, float height, float, float)
{
    if (target) {
        target->vpWidth = width;
        target->vpHeight = height;
        target->hasViewport = true;
    }
}

void ysDevice::RepositionRenderTarget(
    ysRenderTarget *target, float x, float y)
{
    if (target) {
        target->vpX = x;
        target->vpY = y;
        target->hasViewport = true;
    }
}

void ysDevice::CreateIndexBuffer(ysGPUBuffer **buffer, int size, const void *data, bool) {
    auto *buf = new ysGPUBuffer();
    buf->isIndexBuffer = true;
    buf->data.resize(size);
    if (data && size > 0) {
        std::memcpy(buf->data.data(), data, size);
    }
    *buffer = buf;
}

void ysDevice::CreateVertexBuffer(ysGPUBuffer **buffer, int size, const void *data, bool) {
    auto *buf = new ysGPUBuffer();
    buf->isIndexBuffer = false;
    buf->data.resize(size);
    if (data && size > 0) {
        std::memcpy(buf->data.data(), data, size);
    }
    *buffer = buf;
}

void ysDevice::DestroyGPUBuffer(ysGPUBuffer *&buffer) {
    if (buffer && buffer->gpuId != 0) {
        rlUnloadVertexBuffer(buffer->gpuId);
        buffer->gpuId = 0;
    }
    delete buffer;
    buffer = nullptr;
}

void ysDevice::EditBufferData(ysGPUBuffer *buffer, const void *data) {
    if (buffer && data && !buffer->data.empty()) {
        std::memcpy(buffer->data.data(), data, buffer->data.size());
        buffer->dirty = true;
        buffer->dirtyOffset = 0;
        buffer->dirtySize = static_cast<int>(buffer->data.size());
    }
}

void ysDevice::EditBufferDataRange(ysGPUBuffer *buffer, const void *data, int size, int offset) {
    if (buffer && data && size > 0 && offset >= 0 &&
        static_cast<size_t>(offset + size) <= buffer->data.size())
    {
        std::memcpy(buffer->data.data() + offset, data, size);
        buffer->dirty = true;
        buffer->dirtyOffset = offset;
        buffer->dirtySize = size;
    }
}

struct ysAudioSource::Impl {
    ysAudioBuffer *buffer = nullptr;
    AudioStream stream = { 0 };
    std::atomic<int> playCursor{ 0 };
    std::atomic<bool> playing{ false };
    float volume = 1.0f;
    bool streamInitialized = false;
};

static void raylibAudioCallback(void *bufferData, unsigned int frames) {
    int16_t *out = static_cast<int16_t *>(bufferData);
    ysAudioSource::Impl *impl = g_activeAudioSource.load(std::memory_order_acquire);
    if (!impl || !impl->playing.load(std::memory_order_relaxed) || !impl->buffer || impl->buffer->samples.empty()) {
        std::memset(out, 0, frames * sizeof(int16_t));
        return;
    }

    const int total = static_cast<int>(impl->buffer->samples.size());
    int cursor = impl->playCursor.load(std::memory_order_relaxed);
    for (unsigned int i = 0; i < frames; ++i) {
        out[i] = impl->buffer->samples[cursor];
        cursor = (cursor + 1) % total;
    }
    impl->playCursor.store(cursor, std::memory_order_release);
}

ysAudioSource::~ysAudioSource() {
    if (m_impl) {
        ysAudioSource::Impl *expected = m_impl;
        g_activeAudioSource.compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel);
        if (m_impl->streamInitialized) {
            StopAudioStream(m_impl->stream);
            UnloadAudioStream(m_impl->stream);
        }
        delete m_impl;
        m_impl = nullptr;
    }
}

void ysAudioSource::SetMode(Mode mode) {
    if (!m_impl) return;
    if (mode == Mode::Stop) {
        m_impl->playing.store(false);
    } else {
        m_impl->playing.store(true);
        if (m_impl->streamInitialized && !IsAudioStreamPlaying(m_impl->stream)) {
            PlayAudioStream(m_impl->stream);
        }
    }
}

void ysAudioSource::SetPan(float) {}

void ysAudioSource::SetVolume(float volume) {
    if (!m_impl) return;
    m_impl->volume = volume;
    if (m_impl->streamInitialized) {
        SetAudioStreamVolume(m_impl->stream, volume);
    }
}

int ysAudioSource::GetCurrentWritePosition() const {
    if (!m_impl) return 0;
    return m_impl->playCursor.load();
}

void ysAudioSource::LockBufferSegment(
    int offset, int samples, void **data0, int *size0, void **data1, int *size1)
{
    if (!m_impl || !m_impl->buffer || m_impl->buffer->samples.empty()) {
        *data0 = nullptr; *size0 = 0;
        *data1 = nullptr; *size1 = 0;
        return;
    }

    const int total = static_cast<int>(m_impl->buffer->samples.size());
    int start = ((offset % total) + total) % total;
    int first = std::min(samples, total - start);
    int second = samples - first;

    *data0 = &m_impl->buffer->samples[start];
    *size0 = first;
    *data1 = (second > 0) ? &m_impl->buffer->samples[0] : nullptr;
    *size1 = second;
}

void ysAudioSource::UnlockBufferSegments(void *, int, void *, int) {}

ysAudioBuffer *ysAudioDevice::CreateBuffer(const ysAudioParameters *params, int sampleCount) {
    auto *buf = new ysAudioBuffer();
    if (params) buf->params = *params;
    buf->samples.assign(sampleCount, 0);
    return buf;
}

ysAudioSource *ysAudioDevice::CreateSource(ysAudioBuffer *buffer) {
    auto *src = new ysAudioSource();
    src->m_impl = new ysAudioSource::Impl();
    src->m_impl->buffer = buffer;

    if (IsAudioDeviceReady() && buffer) {
        SetAudioStreamBufferSizeDefault(2048);
        src->m_impl->stream = LoadAudioStream(
            buffer->params.m_sampleRate,
            buffer->params.m_bitsPerSample,
            buffer->params.m_channelCount);
        src->m_impl->streamInitialized = true;
        g_activeAudioSource.store(src->m_impl, std::memory_order_release);
        SetAudioStreamCallback(src->m_impl->stream, raylibAudioCallback);
    }
    return src;
}

ysWindowsAudioWaveFile::ysWindowsAudioWaveFile() = default;
ysWindowsAudioWaveFile::~ysWindowsAudioWaveFile() = default;

void ysWindowsAudioWaveFile::OpenFile(const char *fname) {
    m_buffer.clear();
    m_sampleCount = 0;
    if (!fname || !FileExists(fname)) return;

    Wave wave = LoadWave(fname);
    if (wave.data == nullptr) return;

    WaveFormat(&wave, 44100, 16, 1);
    m_sampleCount = static_cast<int>(wave.frameCount);
    m_buffer.resize(m_sampleCount);
    std::memcpy(m_buffer.data(), wave.data, m_sampleCount * sizeof(int16_t));
    UnloadWave(wave);
}

void ysWindowsAudioWaveFile::InitializeInternalBuffer(int) {}
void ysWindowsAudioWaveFile::FillBuffer(int) {}
void ysWindowsAudioWaveFile::CloseFile() {}
void ysWindowsAudioWaveFile::DestroyInternalBuffer() {
    m_buffer.clear();
    m_sampleCount = 0;
}

namespace dbasic {
    void ShaderStage::SetClearColor(const ysVector &col) {
        m_clearColor = col;
    }

    ysError ShaderSet::NewStage(const char *, ShaderStage **stage) {
        *stage = new ShaderStage();
        m_stages.push_back(*stage);
        return ysError::None;
    }

    void ShaderSet::Destroy() {
        for (ShaderStage *s : m_stages) delete s;
        m_stages.clear();
    }

    ShaderStage *ShaderSet::GetStageByFlags(StageEnableFlags flags) const {
        for (ShaderStage *s : m_stages) {
            if ((s->GetFlags() & flags) != 0) return s;
        }
        return nullptr;
    }

    Path Path::Append(const std::string &sub) const {
        std::filesystem::path p(m_path);
        p /= sub;
        return Path(p.string());
    }

    bool Path::Exists() const {
        return std::filesystem::exists(m_path);
    }

    Path GetModulePath() {
        const char *appDir = GetApplicationDirectory();
        if (appDir && appDir[0] != '\0') {
            return Path(appDir);
        }
        return Path(std::filesystem::current_path().string());
    }

    void Console::SetDefaultFontDirectory(const std::string &dir) {
        m_fontDir = dir;
    }

    void TextRenderer::SetFont(Font *) {}

    void TextRenderer::SetColor(const ysVector &color) {
        m_color = color;
    }

    void TextRenderer::RenderText(const std::string &text, float x, float y, float height) {
        if (text.empty()) return;
        if (g_scissorActive) {
            EndScissorMode();
            g_scissorActive = false;
            g_lastScissorTarget = nullptr;
        }
        ::Font font = g_fontLoaded ? g_uiFont : GetFontDefault();
        float screenW = static_cast<float>(::GetScreenWidth());
        float screenH = static_cast<float>(::GetScreenHeight());
        Vector2 pos = { screenW * 0.5f + x, screenH * 0.5f - (y + height * 0.8f) };
        ++g_profTextCalls;
        double t0 = GetTime();
        DrawTextEx(font, text.c_str(), pos, height, 1.0f, srgbVectorToRaylibColor(m_color));
        g_profTextMs += (GetTime() - t0) * 1000.0;
    }

    float TextRenderer::CalculateWidth(const std::string &text, float height) const {
        if (text.empty()) return 0.0f;
        ::Font font = g_fontLoaded ? g_uiFont : GetFontDefault();
        Vector2 sz = MeasureTextEx(font, text.c_str(), height, 1.0f);
        return sz.x;
    }

    void AssetManager::CompileInterchangeFile(const char *, float, bool) {}

    namespace {
        struct YsceCompiledHeader {
            int ObjectCount;
        };

        struct YsceObjectOutputHeader {
            char ObjectName[64];
            char ObjectMaterial[64];

            int ModelIndex;
            int ParentIndex;
            int ParentInstanceIndex;
            int SkeletonIndex;
            int ObjectType;

            ysVector3 Position;
            ysVector3 OrientationEuler;
            ysVector4 Orientation;
            ysVector3 Scale;

            ysVector3 MinExtreme;
            ysVector3 MaxExtreme;

            int NumUVChannels;
            int NumVertices;
            int NumFaces;

            int NumBones;
            int MaxBonesPerVertex;

            unsigned int Flags;
            int VertexDataSize;
        };

        struct YsceLight {
            int LightType;
            float Intensity;
            float CutoffDistance;
            float Distance;
            ysVector3 Color;
            float SpotAngularSize;
            float SpotFade;
        };
    }

    ysError AssetManager::LoadSceneFile(const char *fname, bool) {
        std::string fullPath = std::string(fname) + ".ysce";
        std::ifstream file(fullPath, std::ios::in | std::ios::binary);
        if (!file.is_open()) {
            return ysError::CouldNotOpenFile;
        }

        YsceCompiledHeader fileHeader{};
        file.read(reinterpret_cast<char *>(&fileHeader), sizeof(fileHeader));

        for (int i = 0; i < fileHeader.ObjectCount; ++i) {
            YsceObjectOutputHeader header{};
            file.read(reinterpret_cast<char *>(&header), sizeof(header));
            if (!file) break;

            if (header.ObjectType == 7) { // Light
                YsceLight light{};
                file.read(reinterpret_cast<char *>(&light), sizeof(light));
            } else if (header.ObjectType == 0) { // Geometry
                auto *model = new ModelAsset();
                model->name = header.ObjectName;

                if (header.NumVertices > 0 && header.VertexDataSize > 0) {
                    int stride = header.VertexDataSize / header.NumVertices;
                    std::vector<uint8_t> rawVerts(header.VertexDataSize);
                    file.read(reinterpret_cast<char *>(rawVerts.data()), header.VertexDataSize);

                    model->vertices.resize(header.NumVertices);
                    for (int v = 0; v < header.NumVertices; ++v) {
                        const float *f = reinterpret_cast<const float *>(rawVerts.data() + v * stride);
                        Vertex vert{};
                        vert.Pos = { f[0], f[1], f[2], 1.0f };
                        model->vertices[v] = vert;
                    }
                }

                if (header.NumFaces > 0) {
                    model->indices.resize(header.NumFaces * 3);
                    file.read(
                        reinterpret_cast<char *>(model->indices.data()),
                        sizeof(unsigned short) * header.NumFaces * 3);
                }

                if (header.NumBones > 0) {
                    file.seekg(sizeof(int) * header.NumBones, std::ios::cur);
                }

                m_models.push_back(model);
            }
        }

        return ysError::None;
    }

    ModelAsset *AssetManager::GetModelAsset(const char *name) {
        if (!name) return nullptr;
        for (ModelAsset *m : m_models) {
            if (m->name == name) return m;
        }
        return nullptr;
    }

    void AssetManager::Destroy() {
        for (ModelAsset *m : m_models) {
            if (m->vbo != 0) rlUnloadVertexBuffer(m->vbo);
            if (m->ebo != 0) rlUnloadVertexBuffer(m->ebo);
            if (m->vao != 0) rlUnloadVertexArray(m->vao);
            delete m;
        }
        m_models.clear();
    }

    DeltaEngine::DeltaEngine() = default;
    DeltaEngine::~DeltaEngine() = default;

    void DeltaEngine::CreateGameWindow(const GameEngineSettings &settings) {
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
        InitWindow(settings.WindowWidth, settings.WindowHeight,
                   settings.WindowTitle ? settings.WindowTitle : "Engine Sim");
        SetExitKey(KEY_NULL);
#if !defined(__EMSCRIPTEN__)
        SetTargetFPS(60);
#endif

        if (settings.WindowStyle == ysWindow::WindowStyle::Fullscreen) {
            ToggleFullscreen();
        }

        InitAudioDevice();

        // Load UI font if available
        std::string robotoPath = m_console.GetFontDirectory() + "/Roboto-Regular.ttf";
        if (FileExists(robotoPath.c_str())) {
            g_uiFont = LoadFontEx(robotoPath.c_str(), 48, nullptr, 0);
            SetTextureFilter(g_uiFont.texture, TEXTURE_FILTER_BILINEAR);
            g_fontLoaded = true;
        }

        // Load GPU triangle shader for fast geometry rendering
#if defined(__EMSCRIPTEN__)
        const char *vsCode = R"(
            #version 100
            attribute vec3 vertexPosition;
            uniform mat4 mvp;
            void main() {
                vec4 clip = mvp * vec4(vertexPosition, 1.0);
                gl_Position = vec4(clip.xy, 0.0, clip.w);
            }
        )";
        const char *fsCode = R"(
            #version 100
            precision mediump float;
            uniform vec4 colDiffuse;
            void main() {
                gl_FragColor = colDiffuse;
            }
        )";
#else
        const char *vsCode = R"(
            #version 330
            in vec3 vertexPosition;
            uniform mat4 mvp;
            void main() {
                vec4 clip = mvp * vec4(vertexPosition, 1.0);
                gl_Position = vec4(clip.xy, 0.0, clip.w);
            }
        )";
        const char *fsCode = R"(
            #version 330
            uniform vec4 colDiffuse;
            out vec4 finalColor;
            void main() {
                finalColor = colDiffuse;
            }
        )";
#endif
        g_triShader = LoadShaderFromMemory(vsCode, fsCode);
        g_triMvpLoc = GetShaderLocation(g_triShader, "mvp");
        g_triColorLoc = GetShaderLocation(g_triShader, "colDiffuse");
        g_triShaderLoaded = (g_triShader.id != 0);
        g_sharedVao = rlLoadVertexArray();
    }

    void DeltaEngine::Destroy() {
        if (g_sharedVao != 0) {
            rlUnloadVertexArray(g_sharedVao);
            g_sharedVao = 0;
        }
        if (g_triShaderLoaded) {
            UnloadShader(g_triShader);
            g_triShaderLoaded = false;
        }
        if (g_fontLoaded) {
            UnloadFont(g_uiFont);
            g_fontLoaded = false;
        }
        if (IsAudioDeviceReady()) {
            CloseAudioDevice();
        }
        if (IsWindowReady()) {
            CloseWindow();
        }
    }

    static bool isLikelyGamepadDevice(int jid, bool &isKnownGamepad, bool &isPreferredName) {
#if defined(__EMSCRIPTEN__)
        (void)jid;
        isKnownGamepad = true;
        isPreferredName = true;
        return true;
#else
        isKnownGamepad = (glfwJoystickIsGamepad(jid) != 0);
        isPreferredName = false;

        const char *rawName = glfwGetJoystickName(jid);
        std::string lowerName = rawName ? rawName : "";
        for (char &c : lowerName) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }

        // Reject mice, keyboards, receivers, and non-controller HID devices
        static const char *kRejectTokens[] = {
            "mouse", "keyboard", "touchpad", "trackpad", "trackpoint",
            "consumer control", "system control", "ckb ", "virtual"
        };
        for (const char *tok : kRejectTokens) {
            if (lowerName.find(tok) != std::string::npos) {
                return false;
            }
        }

        int axisCount = 0;
        glfwGetJoystickAxes(jid, &axisCount);
        int buttonCount = 0;
        glfwGetJoystickButtons(jid, &buttonCount);

        static const char *kPreferTokens[] = {
            "xbox", "x-box", "gamepad", "controller", "joystick",
            "dualshock", "dualsense", "playstation", "nintendo", "8bitdo"
        };
        for (const char *tok : kPreferTokens) {
            if (lowerName.find(tok) != std::string::npos) {
                isPreferredName = true;
                break;
            }
        }

        if (isKnownGamepad && axisCount >= 2 && buttonCount >= 6) {
            return true;
        }
        return (axisCount >= 4 && buttonCount >= 10);
#endif
    }

    void DeltaEngine::StartFrame() {
        g_profDrawCalls = 0;
        g_profTriangles = 0;
        g_profTextCalls = 0;
        g_profDrawMs = 0.0;
        g_profTextMs = 0.0;
        m_mouseWheelAccum += static_cast<int>(GetMouseWheelMove());

        // Hot-plug gamepad detection across slots 0..15, filtering out mice/keyboards
        int foundGamepad = -1;
        int bestScore = -1;
        for (int i = 0; i < 4; ++i) {
            if (IsGamepadAvailable(i)) {
                bool isKnown = false;
                bool isPreferred = false;
                if (!isLikelyGamepadDevice(i, isKnown, isPreferred)) {
                    m_ltCalibrated[i] = false;
                    m_rtCalibrated[i] = false;
                    continue;
                }

                if (!isKnown) {
#if !defined(__EMSCRIPTEN__)
                    const char *guid = glfwGetJoystickGUID(i);
                    if (guid && guid[0] != '\0') {
                        const char *jname = glfwGetJoystickName(i);
                        int btnCount = 0;
                        glfwGetJoystickButtons(i, &btnCount);
                        int axCount = 0;
                        glfwGetJoystickAxes(i, &axCount);

                        std::string mapping;
                        if (btnCount >= 14 && axCount >= 6) {
                            // Linux hid_microsoft Xbox Bluetooth layout (15 buttons, 6 axes + hat)
                            mapping = std::string(guid) + "," +
                                (jname ? jname : "Xbox Wireless Controller") +
                                ",a:b0,b:b1,x:b3,y:b4,"
                                "leftshoulder:b6,rightshoulder:b7,back:b10,start:b11,guide:b12,"
                                "leftstick:b13,rightstick:b14,"
                                "leftx:a0,lefty:a1,lefttrigger:a4,rightx:a2,righty:a3,righttrigger:a5,"
                                "dpup:h0.1,dpleft:h0.8,dpdown:h0.4,dpright:h0.2,";
                        } else {
                            // Standard xpad / xpadneo layout
                            mapping = std::string(guid) + "," +
                                (jname ? jname : "Xbox Wireless Controller") +
                                ",a:b0,b:b1,x:b2,y:b3,"
                                "leftshoulder:b4,rightshoulder:b5,back:b6,start:b7,guide:b8,"
                                "leftstick:b9,rightstick:b10,"
                                "leftx:a0,lefty:a1,lefttrigger:a2,rightx:a3,righty:a4,righttrigger:a5,"
                                "dpup:h0.1,dpleft:h0.8,dpdown:h0.4,dpright:h0.2,";
                        }
                        SetGamepadMappings(mapping.c_str());
                    }
#endif
                }

                const int score = (isPreferred ? 2 : 0) + (isKnown ? 1 : 0);
                if (foundGamepad < 0 || score > bestScore) {
                    foundGamepad = i;
                    bestScore = score;
                }

                float lt = GetGamepadAxisMovement(i, GAMEPAD_AXIS_LEFT_TRIGGER);
                if (lt < -0.1f || lt > 0.1f) m_ltCalibrated[i] = true;
                float rt = GetGamepadAxisMovement(i, GAMEPAD_AXIS_RIGHT_TRIGGER);
                if (rt < -0.1f || rt > 0.1f) m_rtCalibrated[i] = true;
            } else {
                m_ltCalibrated[i] = false;
                m_rtCalibrated[i] = false;
            }
        }
        m_activeGamepad = foundGamepad;

        Color clearCol = { 14, 16, 18, 255 };
        if (m_shaderSet && !m_shaderSet->m_stages.empty()) {
            clearCol = srgbVectorToRaylibColor(m_shaderSet->m_stages[0]->m_clearColor);
        }

        BeginDrawing();
        ClearBackground(clearCol);
    }

    void DeltaEngine::EndFrame() {
        if (g_scissorActive) {
            EndScissorMode();
            g_scissorActive = false;
            g_lastScissorTarget = nullptr;
        }
        EndDrawing();
        if (std::getenv("ENGINE_SIM_PROFILE") != nullptr) {
            static int f = 0;
            if ((++f % 30) == 0) {
                fprintf(stderr, "[RENDER_DETAIL] draws=%d tris=%d drawMs=%.2f textCalls=%d textMs=%.2f\n",
                    g_profDrawCalls, g_profTriangles, g_profDrawMs, g_profTextCalls, g_profTextMs);
            }
        }
    }

    bool DeltaEngine::IsOpen() const {
#if defined(__EMSCRIPTEN__)
        return true;
#else
        return !WindowShouldClose();
#endif
    }

    int DeltaEngine::GetScreenWidth() const {
        return ::GetScreenWidth();
    }

    int DeltaEngine::GetScreenHeight() const {
        return ::GetScreenHeight();
    }

    float DeltaEngine::GetFrameLength() const {
        float dt = GetFrameTime();
        return (dt > 0.0f) ? dt : (1.0f / 60.0f);
    }

    float DeltaEngine::GetAverageFramerate() const {
        return static_cast<float>(GetFPS());
    }

    bool DeltaEngine::IsKeyDown(ysKey::Code key) const {
        int k = mapKeyCode(key);
        if (k == KEY_NULL) return false;
        if (key == ysKey::Code::Shift) {
            return ::IsKeyDown(KEY_LEFT_SHIFT) || ::IsKeyDown(KEY_RIGHT_SHIFT);
        }
        return ::IsKeyDown(k);
    }

    bool DeltaEngine::ProcessKeyDown(ysKey::Code key) {
        int k = mapKeyCode(key);
        if (k == KEY_NULL) return false;
        return ::IsKeyPressed(k);
    }

    void DeltaEngine::GetOsMousePos(int *x, int *y) const {
        if (x) *x = GetMouseX();
        if (y) *y = ::GetScreenHeight() - GetMouseY();
    }

    int DeltaEngine::GetMouseWheel() const {
        return m_mouseWheelAccum;
    }

    bool DeltaEngine::ProcessMouseButtonDown(ysMouse::Button button) {
        return ::IsMouseButtonPressed(mapMouseButton(button));
    }

    bool DeltaEngine::ProcessMouseButtonUp(ysMouse::Button button) {
        return ::IsMouseButtonReleased(mapMouseButton(button));
    }

    bool DeltaEngine::IsGamepadConnected() const {
        return m_activeGamepad >= 0 && IsGamepadAvailable(m_activeGamepad);
    }

    std::string DeltaEngine::GetGamepadName() const {
        if (!IsGamepadConnected()) return "";
        const char *name = ::GetGamepadName(m_activeGamepad);
        return name ? std::string(name) : "Gamepad";
    }

    bool DeltaEngine::IsGamepadButtonDown(ysGamepad::Button button) const {
        if (!IsGamepadConnected()) return false;
        return ::IsGamepadButtonDown(m_activeGamepad, mapGamepadButton(button));
    }

    bool DeltaEngine::ProcessGamepadButtonDown(ysGamepad::Button button) {
        if (!IsGamepadConnected()) return false;
        return ::IsGamepadButtonPressed(m_activeGamepad, mapGamepadButton(button));
    }

    float DeltaEngine::GetGamepadAxis(ysGamepad::Axis axis) const {
        if (!IsGamepadConnected()) return 0.0f;
        return GetGamepadAxisMovement(m_activeGamepad, mapGamepadAxis(axis));
    }

    float DeltaEngine::GetGamepadTrigger(ysGamepad::Axis trigger) const {
        if (!IsGamepadConnected()) return 0.0f;
#if defined(__EMSCRIPTEN__)
        EmscriptenGamepadEvent gp{};
        if (emscripten_get_gamepad_status(m_activeGamepad, &gp) == EMSCRIPTEN_RESULT_SUCCESS && gp.connected) {
            // W3C Standard Gamepad API maps LT to analogButton[6] and RT to analogButton[7] (0.0 .. 1.0)
            const int btnIdx = (trigger == ysGamepad::Axis::LeftTrigger) ? 6 : 7;
            if (gp.numButtons > btnIdx) {
                return std::clamp(static_cast<float>(gp.analogButton[btnIdx]), 0.0f, 1.0f);
            }
            if (gp.numAxes >= 6) {
                const int axIdx = (trigger == ysGamepad::Axis::LeftTrigger) ? 4 : 5;
                return std::clamp((static_cast<float>(gp.axis[axIdx]) + 1.0f) * 0.5f, 0.0f, 1.0f);
            }
        }
        const int btn = (trigger == ysGamepad::Axis::LeftTrigger)
            ? GAMEPAD_BUTTON_LEFT_TRIGGER_2
            : GAMEPAD_BUTTON_RIGHT_TRIGGER_2;
        return ::IsGamepadButtonDown(m_activeGamepad, btn) ? 1.0f : 0.0f;
#else
        const bool calibrated = (trigger == ysGamepad::Axis::LeftTrigger)
            ? m_ltCalibrated[m_activeGamepad]
            : m_rtCalibrated[m_activeGamepad];
        if (!calibrated) return 0.0f;
        const float raw = GetGamepadAxisMovement(m_activeGamepad, mapGamepadAxis(trigger));
        return std::clamp((raw + 1.0f) * 0.5f, 0.0f, 1.0f);
#endif
    }

    static void ensureGpuBuffersUploaded(ysGPUBuffer *vertexBuffer, ysGPUBuffer *indexBuffer) {
        if (vertexBuffer->gpuId == 0) {
            vertexBuffer->gpuId = rlLoadVertexBuffer(
                vertexBuffer->data.data(),
                static_cast<int>(vertexBuffer->data.size()),
                true);
            vertexBuffer->dirty = false;
        } else if (vertexBuffer->dirty) {
            if (vertexBuffer->dirtySize > 0) {
                rlUpdateVertexBuffer(
                    vertexBuffer->gpuId,
                    vertexBuffer->data.data() + vertexBuffer->dirtyOffset,
                    vertexBuffer->dirtySize,
                    vertexBuffer->dirtyOffset);
            }
            vertexBuffer->dirty = false;
        }

        if (indexBuffer->gpuId == 0) {
            indexBuffer->gpuId = rlLoadVertexBufferElement(
                indexBuffer->data.data(),
                static_cast<int>(indexBuffer->data.size()),
                true);
            indexBuffer->dirty = false;
        } else if (indexBuffer->dirty) {
            if (indexBuffer->dirtySize > 0) {
                rlUpdateVertexBufferElements(
                    indexBuffer->gpuId,
                    indexBuffer->data.data() + indexBuffer->dirtyOffset,
                    indexBuffer->dirtySize,
                    indexBuffer->dirtyOffset);
            }
            indexBuffer->dirty = false;
        }
    }

    static void drawGpuIndexed(
        ShaderStage *stage,
        unsigned int vao,
        unsigned int vbo,
        unsigned int ebo,
        int baseIndex,
        int baseVertex,
        int faceCount)
    {
        if (!stage || !stage->m_screenVars || !stage->m_objectVars || faceCount <= 0) return;

        const ysMatrix &proj = stage->m_screenVars->Projection;
        const ysMatrix &view = stage->m_screenVars->CameraView;
        const ysMatrix &obj = stage->m_objectVars->Transform;
        ysMatrix mvp = ysMath::MatMult(proj, ysMath::MatMult(view, obj));

        const float screenW = static_cast<float>(::GetScreenWidth());
        const float screenH = static_cast<float>(::GetScreenHeight());

        bool scissor = false;
        float vpX = 0.0f, vpY = 0.0f, vpW = screenW, vpH = screenH;
        if (stage->m_renderTarget && stage->m_renderTarget->hasViewport &&
            stage->m_renderTarget->vpWidth > 0.0f && stage->m_renderTarget->vpHeight > 0.0f)
        {
            vpX = stage->m_renderTarget->vpX;
            vpY = stage->m_renderTarget->vpY;
            vpW = stage->m_renderTarget->vpWidth;
            vpH = stage->m_renderTarget->vpHeight;
            scissor = true;

            // Map NDC [-1, 1] into viewport sub-region of the screen
            const float sx = vpW / screenW;
            const float sy = vpH / screenH;
            const float ox = (vpX + vpW * 0.5f) / screenW * 2.0f - 1.0f;
            const float oy = 1.0f - (vpY + vpH * 0.5f) / screenH * 2.0f;
            ysMatrix vpMat = ysMath::LoadIdentity();
            vpMat.rows[0].x = sx;
            vpMat.rows[0].w = ox;
            vpMat.rows[1].y = sy;
            vpMat.rows[1].w = oy;
            mvp = ysMath::MatMult(vpMat, mvp);
        }

        // Flush any pending 2D/text batch before issuing custom VAO draw
        rlDrawRenderBatchActive();

        if (scissor) {
            if (!g_scissorActive || g_lastScissorTarget != stage->m_renderTarget) {
                if (g_scissorActive) EndScissorMode();
                BeginScissorMode(
                    static_cast<int>(vpX),
                    static_cast<int>(vpY),
                    static_cast<int>(vpW),
                    static_cast<int>(vpH));
                g_scissorActive = true;
                g_lastScissorTarget = stage->m_renderTarget;
            }
        } else if (g_scissorActive) {
            EndScissorMode();
            g_scissorActive = false;
            g_lastScissorTarget = nullptr;
        }

        ++g_profDrawCalls;
        g_profTriangles += faceCount;
        double t0 = GetTime();

        const Color col = linearVectorToRaylibColor(stage->m_objectVars->BaseColor);
        const float col4[4] = {
            col.r / 255.0f,
            col.g / 255.0f,
            col.b / 255.0f,
            col.a / 255.0f
        };

        rlEnableShader(g_triShader.id);
        rlSetUniformMatrix(g_triMvpLoc, *reinterpret_cast<const Matrix *>(&mvp));
        rlSetUniform(g_triColorLoc, col4, SHADER_UNIFORM_VEC4, 1);

        rlEnableVertexArray(vao);
        rlEnableVertexBuffer(vbo);
        rlSetVertexAttribute(0, 3, RL_FLOAT, false, sizeof(Vertex), baseVertex * static_cast<int>(sizeof(Vertex)));
        rlEnableVertexAttribute(0);
        rlEnableVertexBufferElement(ebo);

        rlDrawVertexArrayElements(baseIndex, faceCount * 3, nullptr);

        rlDisableVertexArray();
        rlDisableVertexBuffer();
        rlDisableVertexBufferElement();
        rlDisableShader();

        g_profDrawMs += (GetTime() - t0) * 1000.0;
    }

    void DeltaEngine::DrawGeneric(
        StageEnableFlags flags,
        ysGPUBuffer *indexBuffer,
        ysGPUBuffer *vertexBuffer,
        int,
        int baseIndex,
        int baseVertex,
        int faceCount,
        bool,
        int)
    {
        if (!m_shaderSet || !indexBuffer || !vertexBuffer || !g_triShaderLoaded) return;
        ShaderStage *stage = m_shaderSet->GetStageByFlags(flags);
        ensureGpuBuffersUploaded(vertexBuffer, indexBuffer);
        drawGpuIndexed(
            stage,
            g_sharedVao,
            vertexBuffer->gpuId,
            indexBuffer->gpuId,
            baseIndex,
            baseVertex,
            faceCount);
    }

    void DeltaEngine::DrawModel(
        StageEnableFlags flags,
        ModelAsset *model,
        int)
    {
        if (!m_shaderSet || !model || model->vertices.empty() || model->indices.empty() || !g_triShaderLoaded) return;
        if (model->vbo == 0) {
            model->vao = rlLoadVertexArray();
            model->vbo = rlLoadVertexBuffer(
                model->vertices.data(),
                static_cast<int>(model->vertices.size() * sizeof(Vertex)),
                false);
            model->ebo = rlLoadVertexBufferElement(
                model->indices.data(),
                static_cast<int>(model->indices.size() * sizeof(unsigned short)),
                false);
        }
        ShaderStage *stage = m_shaderSet->GetStageByFlags(flags);
        drawGpuIndexed(
            stage,
            model->vao,
            model->vbo,
            model->ebo,
            0,
            0,
            static_cast<int>(model->indices.size() / 3));
    }

    static Color rgbaToRaylibColor(uint32_t rgba) {
        return Color{
            static_cast<uint8_t>((rgba >> 24) & 0xFF),
            static_cast<uint8_t>((rgba >> 16) & 0xFF),
            static_cast<uint8_t>((rgba >> 8) & 0xFF),
            static_cast<uint8_t>(rgba & 0xFF)
        };
    }

    void DeltaEngine::DrawOverlayRect(float x, float y, float w, float h, uint32_t rgba) {
        DrawRectangle(
            static_cast<int>(x),
            static_cast<int>(y),
            static_cast<int>(w),
            static_cast<int>(h),
            rgbaToRaylibColor(rgba));
    }

    void DeltaEngine::DrawOverlayRectOutline(
        float x, float y, float w, float h, float thickness, uint32_t rgba)
    {
        DrawRectangleLinesEx(
            Rectangle{ x, y, w, h },
            thickness,
            rgbaToRaylibColor(rgba));
    }

    void DeltaEngine::DrawOverlayText(
        const std::string &text, float x, float y, float fontSize, uint32_t rgba)
    {
        if (text.empty()) return;
        ::Font font = g_fontLoaded ? g_uiFont : GetFontDefault();
        DrawTextEx(font, text.c_str(), Vector2{ x, y }, fontSize, 1.0f, rgbaToRaylibColor(rgba));
    }
}
