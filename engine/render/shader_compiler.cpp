#include "shader_compiler.hpp"

#include <cstring>
#include <stdexcept>

#if defined(_WIN32)
#include <d3dcompiler.h>
#endif

namespace engine::render {

CompiledShader compileHlsl(const char* source, const char* entry, rhi::ShaderStage stage) {
#if defined(_WIN32)
    const char* profile = stage == rhi::ShaderStage::Vertex ? "vs_5_1" : "ps_5_1";
    const UINT flags = D3DCOMPILE_ENABLE_STRICTNESS
#ifdef NDEBUG
                       | D3DCOMPILE_OPTIMIZATION_LEVEL3
#else
                       | D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION
#endif
        ;

    ID3DBlob* blob = nullptr;
    ID3DBlob* errors = nullptr;
    const HRESULT hr = D3DCompile(source, std::strlen(source), nullptr, nullptr, nullptr,
                                  entry, profile, flags, 0, &blob, &errors);

    if (FAILED(hr)) {
        std::string message = "HLSL compile failed";
        if (errors) {
            message = static_cast<const char*>(errors->GetBufferPointer());
            errors->Release();
        }
        if (blob) blob->Release();
        throw std::runtime_error(message);
    }

    CompiledShader result;
    result.stage = stage;
    result.bytecode.resize(blob->GetBufferSize());
    std::memcpy(result.bytecode.data(), blob->GetBufferPointer(), blob->GetBufferSize());
    blob->Release();
    if (errors) errors->Release();
    return result;
#else
    (void)source;
    (void)entry;
    (void)stage;
    throw std::runtime_error("compileHlsl disponível somente no Windows");
#endif
}

} // namespace engine::render
