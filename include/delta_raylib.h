#ifndef DELTA_RAYLIB_COMPAT_H
#define DELTA_RAYLIB_COMPAT_H

#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <string>
#include <vector>

// Error handling macros compatible with delta-studio
enum class ysError {
    None = 0,
    InvalidOperation,
    UnsupportedType,
    CouldNotOpenFile
};

#define YDS_ERROR_DECLARE(callName) ysError _yds_err = ysError::None; (void)_yds_err
#define YDS_ERROR_RETURN(err) (err)
#define YDS_ERROR_RETURN_MSG(err, msg) (err)
#define YDS_NESTED_ERROR_CALL(call) do { ysError _e = (call); if (_e != ysError::None) return _e; } while (0)

// Basic math types
struct ysVector2 {
    float x = 0.0f;
    float y = 0.0f;

    ysVector2() = default;
    ysVector2(float x_, float y_) : x(x_), y(y_) {}
};

struct ysVector3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    ysVector3() = default;
    ysVector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
};

struct ysVector4 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;

    ysVector4() = default;
    ysVector4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_) {}
    void Set(float x_, float y_, float z_ = 0.0f, float w_ = 0.0f) {
        x = x_; y = y_; z = z_; w = w_;
    }
};

using ysVector = ysVector4;
using SampleOffset = int;

struct ysMatrix {
    ysVector rows[4];
};

namespace ysMath {
    namespace Constants {
        constexpr float PI = 3.14159265358979323846f;
        constexpr float TWO_PI = 2.0f * PI;
        inline const ysVector One = { 1.0f, 1.0f, 1.0f, 1.0f };
        inline const ysVector Zero = { 0.0f, 0.0f, 0.0f, 0.0f };
        inline const ysVector XAxis = { 1.0f, 0.0f, 0.0f, 0.0f };
        inline const ysVector YAxis = { 0.0f, 1.0f, 0.0f, 0.0f };
        inline const ysVector ZAxis = { 0.0f, 0.0f, 1.0f, 0.0f };
        inline const ysMatrix Identity = {{
            { 1.0f, 0.0f, 0.0f, 0.0f },
            { 0.0f, 1.0f, 0.0f, 0.0f },
            { 0.0f, 0.0f, 1.0f, 0.0f },
            { 0.0f, 0.0f, 0.0f, 1.0f }
        }};
    }

    inline ysVector LoadScalar(float s) { return { s, s, s, s }; }
    inline ysVector LoadVector(float x = 0.0f, float y = 0.0f, float z = 0.0f, float w = 0.0f) {
        return { x, y, z, w };
    }
    inline ysVector LoadVector(const ysVector3 &v, float w = 0.0f) {
        return { v.x, v.y, v.z, w };
    }
    inline ysVector LoadVector(const ysVector4 &v) { return v; }
    inline ysVector ExtendVector(const ysVector &v) { return { v.x, v.y, v.z, 1.0f }; }
    inline ysVector4 GetVector4(const ysVector &v) { return v; }
    inline float GetScalar(const ysVector &v) { return v.x; }

    inline ysVector Add(const ysVector &a, const ysVector &b) {
        return { a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
    }
    inline ysVector Sub(const ysVector &a, const ysVector &b) {
        return { a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w };
    }
    inline ysVector Mul(const ysVector &a, const ysVector &b) {
        return { a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w };
    }
    inline ysVector Dot(const ysVector &a, const ysVector &b) {
        float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
        return { d, d, d, d };
    }
    inline ysVector Cross(const ysVector &a, const ysVector &b) {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x,
            0.0f
        };
    }
    inline ysVector Magnitude(const ysVector &v) {
        float m = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
        return { m, m, m, m };
    }
    inline ysVector Normalize(const ysVector &v) {
        float m = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
        if (m < 1e-12f) return { 0.0f, 0.0f, 0.0f, 0.0f };
        float inv = 1.0f / m;
        return { v.x * inv, v.y * inv, v.z * inv, v.w * inv };
    }

    inline ysMatrix LoadIdentity() { return Constants::Identity; }
    inline ysMatrix LoadMatrix(const ysVector &r0, const ysVector &r1, const ysVector &r2, const ysVector &r3) {
        return {{ r0, r1, r2, r3 }};
    }
    inline ysMatrix Transpose(const ysMatrix &m) {
        return {{
            { m.rows[0].x, m.rows[1].x, m.rows[2].x, m.rows[3].x },
            { m.rows[0].y, m.rows[1].y, m.rows[2].y, m.rows[3].y },
            { m.rows[0].z, m.rows[1].z, m.rows[2].z, m.rows[3].z },
            { m.rows[0].w, m.rows[1].w, m.rows[2].w, m.rows[3].w }
        }};
    }
    ysMatrix MatMult(const ysMatrix &a, const ysMatrix &b);
    ysVector MatMult(const ysMatrix &m, const ysVector &v);
    ysMatrix TranslationTransform(const ysVector &t);
    ysMatrix ScaleTransform(const ysVector &s);
    ysMatrix RotationTransform(const ysVector &axis, float angle);
    ysMatrix OrthographicProjection(float width, float height, float nearPlane, float farPlane);
    ysMatrix CameraTarget(const ysVector &eye, const ysVector &target, const ysVector &up);
}

namespace ysColor {
    float srgbToLinearChannel(float c);
    float linearToSrgbChannel(float c);
    ysVector srgbiToLinear(int r, int g, int b, int a = 255);
    ysVector srgbiToLinear(uint32_t hex);
    ysVector linearToSrgb(const ysVector &c);
}

// Context, Window, Input
class ysContextObject {
public:
    enum class DeviceAPI {
        Unknown,
        DirectX10,
        DirectX11,
        OpenGL4_0,
        Vulkan,
        Raylib
    };
};

class ysWindow {
public:
    enum class WindowStyle {
        Windowed,
        Fullscreen
    };

    void SetWindowStyle(WindowStyle style);
    WindowStyle GetWindowStyle() const;
    bool IsActive() const;
    int GetGameWidth() const;
    int GetGameHeight() const;
    int GetScreenWidth() const { return GetGameWidth(); }
    int GetScreenHeight() const { return GetGameHeight(); }
};

namespace ysKey {
    enum class Code {
        A, B, C, D, E, F, G, H, I, J, K, L, M,
        N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
        N0, N1, N2, N3, N4, N5, N6, N7, N8, N9,
        Up, Down, Left, Right,
        Space, Return, Escape, Tab, Shift, Insert,
        F1, F2, F3,
        OEM_Comma
    };
}

namespace ysMouse {
    enum class Button {
        Left,
        Right,
        Middle
    };
}

namespace ysGamepad {
    enum class Button {
        FaceDown,    // Xbox A
        FaceRight,   // Xbox B
        FaceLeft,    // Xbox X
        FaceUp,      // Xbox Y
        LeftBumper,  // Xbox LB
        RightBumper, // Xbox RB
        DpadUp,
        DpadDown,
        DpadLeft,
        DpadRight,
        Start,
        Back
    };

    enum class Axis {
        LeftX,
        LeftY,
        RightX,
        RightY,
        LeftTrigger,
        RightTrigger
    };
}

// GPU / Rendering abstractions
class ysRenderTarget {
public:
    float vpX = 0.0f;
    float vpY = 0.0f;
    float vpWidth = 0.0f;
    float vpHeight = 0.0f;
    bool hasViewport = false;
};
class ysInputLayout {};
class ysShaderProgram {};

class ysGPUBuffer {
public:
    std::vector<uint8_t> data;
    bool isIndexBuffer = false;
    unsigned int gpuId = 0;
    bool dirty = true;
    int dirtyOffset = 0;
    int dirtySize = 0;
};

class ysDevice {
public:
    void CreateSubRenderTarget(
        ysRenderTarget **target,
        ysRenderTarget *parent,
        int x, int y, int width, int height);
    void ResizeRenderTarget(
        ysRenderTarget *target,
        float width, float height, float pWidth, float pHeight);
    void RepositionRenderTarget(
        ysRenderTarget *target,
        float x, float y);
    void CreateIndexBuffer(ysGPUBuffer **buffer, int size, const void *data, bool mirror = true);
    void CreateVertexBuffer(ysGPUBuffer **buffer, int size, const void *data, bool mirror = true);
    void DestroyGPUBuffer(ysGPUBuffer *&buffer);
    void EditBufferData(ysGPUBuffer *buffer, const void *data);
    void EditBufferDataRange(ysGPUBuffer *buffer, const void *data, int size, int offset);
};

// Audio abstractions
struct ysAudioParameters {
    int m_bitsPerSample = 16;
    int m_channelCount = 1;
    int m_sampleRate = 44100;
};

class ysAudioBuffer {
public:
    std::vector<int16_t> samples;
    ysAudioParameters params;
};

class ysAudioSource {
public:
    enum class Mode {
        Play,
        Loop,
        Stop
    };

    ~ysAudioSource();

    void SetMode(Mode mode);
    void SetPan(float pan);
    void SetVolume(float volume);

    int GetCurrentWritePosition() const;
    void LockBufferSegment(
        int offset,
        int samples,
        void **data0,
        int *size0,
        void **data1,
        int *size1);
    void UnlockBufferSegments(void *data0, int size0, void *data1, int size1);

    struct Impl;
    Impl *m_impl = nullptr;
};

class ysAudioDevice {
public:
    ysAudioBuffer *CreateBuffer(const ysAudioParameters *params, int sampleCount);
    ysAudioSource *CreateSource(ysAudioBuffer *buffer);
};

class ysWindowsAudioWaveFile {
public:
    ysWindowsAudioWaveFile();
    ~ysWindowsAudioWaveFile();

    void OpenFile(const char *fname);
    void InitializeInternalBuffer(int sampleCount);
    void FillBuffer(int offset);
    void CloseFile();
    void DestroyInternalBuffer();

    int GetSampleCount() const { return m_sampleCount; }
    const void *GetBuffer() const { return m_buffer.data(); }

private:
    std::vector<int16_t> m_buffer;
    int m_sampleCount = 0;
};

namespace dbasic {
    struct Vertex {
        ysVector4 Pos = { 0.0f, 0.0f, 0.0f, 0.0f };
        ysVector2 TexCoord = { 0.0f, 0.0f };
        ysVector4 Normal = { 0.0f, 0.0f, 0.0f, 0.0f };
    };

    struct ShaderObjectVariables {
        ysMatrix Transform = ysMath::Constants::Identity;
        float TexOffset[2] = { 0.0f, 0.0f };
        float TexScale[2] = { 1.0f, 1.0f };
        float Scale[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
        ysVector4 BaseColor = { 1.0f, 1.0f, 1.0f, 1.0f };
        ysVector4 Emission = { 0.0f, 0.0f, 0.0f, 0.0f };
        int ColorReplace = 0;
        int Lit = 1;
    };

    struct ShaderScreenVariables {
        ysMatrix CameraView = ysMath::Constants::Identity;
        ysMatrix Projection = ysMath::Constants::Identity;
        ysVector4 Eye = { 0.0f, 0.0f, 0.0f, 0.0f };
        ysVector4 FogColor = { 0.0f, 0.0f, 0.0f, 1.0f };
        float FogNear = 10.0f;
        float FogFar = 100.0f;
    };

    struct LightingControls {};
    class Material {};

    using StageEnableFlags = unsigned int;

    class ShaderStage {
    public:
        enum class Type {
            FullPass
        };

        struct ConstantBufferBinding {
            enum class BufferType {
                SceneData,
                ObjectData
            };
        };

        void SetInputLayout(ysInputLayout *) {}
        void SetRenderTarget(ysRenderTarget *rt) { m_renderTarget = rt; }
        void SetShaderProgram(ysShaderProgram *) {}
        void SetFlagBit(int bit) { m_flagBit = bit; }
        void SetClearTarget(bool clear) { m_clearTarget = clear; }
        void SetType(Type) {}
        void SetClearColor(const ysVector &col);

        StageEnableFlags GetFlags() const { return (1u << m_flagBit); }

        template <typename T>
        void NewConstantBuffer(
            const char *name,
            int slot,
            ConstantBufferBinding::BufferType type,
            T *ptr)
        {
            if (std::strcmp(name, "Buffer::ScreenData") == 0) {
                m_screenVars = reinterpret_cast<ShaderScreenVariables *>(ptr);
            } else if (std::strcmp(name, "Buffer::ObjectData") == 0) {
                m_objectVars = reinterpret_cast<ShaderObjectVariables *>(ptr);
            }
        }

        int m_flagBit = 0;
        bool m_clearTarget = true;
        ysVector m_clearColor = { 0.0f, 0.0f, 0.0f, 1.0f };
        ysRenderTarget *m_renderTarget = nullptr;
        ShaderScreenVariables *m_screenVars = nullptr;
        ShaderObjectVariables *m_objectVars = nullptr;
    };

    class ShaderSet {
    public:
        ysError NewStage(const char *name, ShaderStage **stage);
        void Destroy();
        ShaderStage *GetStageByFlags(StageEnableFlags flags) const;

        std::vector<ShaderStage *> m_stages;
    };

    class ShaderBase {
    public:
        virtual ~ShaderBase() = default;
    };

    struct ModelAsset {
        std::string name;
        std::vector<Vertex> vertices;
        std::vector<unsigned short> indices;
        unsigned int vao = 0;
        unsigned int vbo = 0;
        unsigned int ebo = 0;
    };

    class Path {
    public:
        Path() = default;
        explicit Path(const std::string &p) : m_path(p) {}

        Path Append(const std::string &sub) const;
        bool Exists() const;
        std::string ToString() const { return m_path; }

    private:
        std::string m_path;
    };

    Path GetModulePath();

    class Font {};
    class Console {
    public:
        void SetDefaultFontDirectory(const std::string &dir);
        Font *GetFont() { return &m_font; }
        const std::string &GetFontDirectory() const { return m_fontDir; }

    private:
        Font m_font;
        std::string m_fontDir;
    };

    class UiRenderer {};

    class DeltaEngine;

    class TextRenderer {
    public:
        void SetEngine(DeltaEngine *engine) { m_engine = engine; }
        void SetRenderer(UiRenderer *) {}
        void SetFont(Font *font);
        void SetColor(const ysVector &color);
        void RenderText(const std::string &text, float x, float y, float height);
        float CalculateWidth(const std::string &text, float height) const;

    private:
        DeltaEngine *m_engine = nullptr;
        ysVector m_color = { 1.0f, 1.0f, 1.0f, 1.0f };
    };

    class AssetManager {
    public:
        void SetEngine(DeltaEngine *engine) { m_engine = engine; }
        void CompileInterchangeFile(const char *fname, float scale = 1.0f, bool force = false);
        ysError LoadSceneFile(const char *fname, bool placeInVram = true);
        ModelAsset *GetModelAsset(const char *name);
        void Destroy();

    private:
        DeltaEngine *m_engine = nullptr;
        std::vector<ModelAsset *> m_models;
    };

    class DeltaEngine {
    public:
        struct GameEngineSettings {
            ysContextObject::DeviceAPI API = ysContextObject::DeviceAPI::Raylib;
            bool DepthBuffer = false;
            void *Instance = nullptr;
            const char *ShaderDirectory = nullptr;
            const char *WindowTitle = "Engine Sim";
            int WindowPositionX = 0;
            int WindowPositionY = 0;
            ysWindow::WindowStyle WindowStyle = ysWindow::WindowStyle::Windowed;
            int WindowWidth = 1920;
            int WindowHeight = 1080;
        };

        DeltaEngine();
        ~DeltaEngine();

        void CreateGameWindow(const GameEngineSettings &settings);
        void Destroy();

        void StartFrame();
        void EndFrame();
        bool IsOpen() const;

        void InitializeShaderSet(ShaderSet *) {}
        void InitializeConsoleShaders(ShaderSet *) {}
        void SetShaderSet(ShaderSet *set) { m_shaderSet = set; }

        Console *GetConsole() { return &m_console; }
        ysDevice *GetDevice() { return &m_device; }
        ysWindow *GetGameWindow() { return &m_window; }
        ysAudioDevice *GetAudioDevice() { return &m_audioDevice; }
        UiRenderer *GetUiRenderer() { return &m_uiRenderer; }
        ysRenderTarget *GetScreenRenderTarget() { return &m_screenRenderTarget; }
        ysShaderProgram *GetDefaultShaderProgram() { return &m_defaultShaderProgram; }
        ysInputLayout *GetDefaultInputLayout() { return &m_defaultInputLayout; }

        int GetScreenWidth() const;
        int GetScreenHeight() const;
        float GetFrameLength() const;
        float GetAverageFramerate() const;

        bool IsKeyDown(ysKey::Code key) const;
        bool ProcessKeyDown(ysKey::Code key);
        void GetOsMousePos(int *x, int *y) const;
        int GetMouseWheel() const;
        bool ProcessMouseButtonDown(ysMouse::Button button);
        bool ProcessMouseButtonUp(ysMouse::Button button);

        bool IsGamepadConnected() const;
        int GetActiveGamepad() const { return m_activeGamepad; }
        std::string GetGamepadName() const;
        bool IsGamepadButtonDown(ysGamepad::Button button) const;
        bool ProcessGamepadButtonDown(ysGamepad::Button button);
        float GetGamepadAxis(ysGamepad::Axis axis) const;
        float GetGamepadTrigger(ysGamepad::Axis trigger) const;

        void DrawGeneric(
            StageEnableFlags flags,
            ysGPUBuffer *indexBuffer,
            ysGPUBuffer *vertexBuffer,
            int vertexSize,
            int baseIndex,
            int baseVertex,
            int faceCount,
            bool depthTest,
            int layer);

        void DrawModel(
            StageEnableFlags flags,
            ModelAsset *model,
            int layer);

        void DrawOverlayRect(float x, float y, float w, float h, uint32_t rgba);
        void DrawOverlayRectOutline(float x, float y, float w, float h, float thickness, uint32_t rgba);
        void DrawOverlayText(const std::string &text, float x, float y, float fontSize, uint32_t rgba);

    private:
        Console m_console;
        ysDevice m_device;
        ysWindow m_window;
        ysAudioDevice m_audioDevice;
        UiRenderer m_uiRenderer;
        ysRenderTarget m_screenRenderTarget;
        ysShaderProgram m_defaultShaderProgram;
        ysInputLayout m_defaultInputLayout;
        ShaderSet *m_shaderSet = nullptr;
        int m_mouseWheelAccum = 0;
        int m_activeGamepad = -1;
        bool m_ltCalibrated[4] = { false, false, false, false };
        bool m_rtCalibrated[4] = { false, false, false, false };
    };
}

#endif /* DELTA_RAYLIB_COMPAT_H */
