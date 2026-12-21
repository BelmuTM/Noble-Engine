#include "SlangCompiler.h"

#include "common/Utility.h"

#include "core/debug/Logger.h"

namespace Noble {

Expected<void> SlangCompiler::create() {

    constexpr SlangGlobalSessionDesc globalSessionDesc = {};

    const SlangResult globalSessionResult = slang::createGlobalSession(&globalSessionDesc, _globalSession.writeRef());

    if (SLANG_FAILED(globalSessionResult)) {
        return NB_FAIL("SlangCompiler", "Failed to create Slang global session.");
    }

    const slang::TargetDesc targetDesc{
        .format  = SLANG_SPIRV,
        .profile = _globalSession->findProfile("spirv_1_5")
    };

    slang::CompilerOptionEntry compilerOptions[] = {
        {
            .name  = slang::CompilerOptionName::EmitSpirvDirectly,
            .value = {.kind = slang::CompilerOptionValueKind::Int, .intValue0 = 1,}
        },
        {
            .name  = slang::CompilerOptionName::VulkanUseEntryPointName,
            .value = {.kind = slang::CompilerOptionValueKind::Int, .intValue0 = 1}
        },
        /*
        {
            .name  = slang::CompilerOptionName::PreserveParameters,
            .value = {.kind = slang::CompilerOptionValueKind::Int, .intValue0 = 1}
        }
        */
    };

    const slang::SessionDesc sessionDesc{
        .targets                  = &targetDesc,
        .targetCount              = 1,
        .defaultMatrixLayoutMode  = SLANG_MATRIX_LAYOUT_COLUMN_MAJOR,
        .searchPaths              = SEARCH_PATHS,
        .searchPathCount          = std::size(SEARCH_PATHS),
        .compilerOptionEntries    = compilerOptions,
        .compilerOptionEntryCount = std::size(compilerOptions)
    };

    const SlangResult sessionResult = _globalSession->createSession(sessionDesc, _session.writeRef());

    if (SLANG_FAILED(sessionResult)) {
        return NB_FAIL("SlangCompiler", "Failed to create Slang session.");
    }

    return {};
}

SlangCompiler::~SlangCompiler() {
    _session       = nullptr;
    _globalSession = nullptr;
    slang::shutdown();
}

Expected<ShaderBinary> SlangCompiler::compile(const std::string& path) const {

    ShaderBinary binary{};

    // Read slang source

    std::string slangSource;
    NB_TRY_ASSIGN(slangSource, Utility::readFileAsString(path));

    Slang::ComPtr<slang::IBlob> diagnostics;

    // Load module

    slang::IModule* module = _session->loadModuleFromSourceString(
        Utility::getFileName(path).c_str(),
        (AssetPaths::SHADERS + path).c_str(),
        slangSource.c_str(),
        diagnostics.writeRef()
    );

    if (diagnostics) {
        const auto diagnosticsBlobContent = std::string(static_cast<const char*>(diagnostics->getBufferPointer()));
        Logger::debug(diagnosticsBlobContent);
    }

    if (!module) {
        return NB_FAIL("SlangCompiler", "Failed to compile Slang shader: failed to load module \"" + path + "\".");
    }

    const SlangInt entryPointCount = module->getDefinedEntryPointCount();

    for (SlangInt32 i = 0; i < entryPointCount; i++) {

        // Fetch entry point

        Slang::ComPtr<slang::IEntryPoint> entryPoint;

        const SlangResult entryPointResult = module->getDefinedEntryPoint(i, entryPoint.writeRef());

        if (SLANG_FAILED(entryPointResult)) {
            return NB_FAIL("SlangCompiler", "Failed to compile Slang shader: failed to find entry point for module \"" + path + "\".");
        }

        // Create program from composite component

        slang::IComponentType* components[] = { module, entryPoint };

        Slang::ComPtr<slang::IComponentType> program;

        const SlangResult componentResult = _session->createCompositeComponentType(
            components, 2, program.writeRef(), diagnostics.writeRef()
        );

        if (diagnostics) {
            const auto diagnosticsBlobContent = std::string(static_cast<const char*>(diagnostics->getBufferPointer()));
            Logger::debug(diagnosticsBlobContent);
        }

        if (SLANG_FAILED(componentResult)) {
            return NB_FAIL("SlangCompiler", "Failed to compile Slang shader: failed to create program for module \"" + path + "\".");
        }

        // Link program

        Slang::ComPtr<slang::IComponentType> linkedProgram;

        const SlangResult linkProgramResult = program->link(linkedProgram.writeRef(), diagnostics.writeRef());

        if (diagnostics) {
            const auto diagnosticsBlobContent = std::string(static_cast<const char*>(diagnostics->getBufferPointer()));
            Logger::debug(diagnosticsBlobContent);
        }

        if (SLANG_FAILED(linkProgramResult)) {
            return NB_FAIL("SlangCompiler", "Failed to compile Slang shader: failed to link program for module \"" + path + "\".");
        }

        // Fetch bytecode

        Slang::ComPtr<slang::IBlob> entryPointCode;

        const SlangResult entryPointCodeResult = linkedProgram->getEntryPointCode(
            0, 0, entryPointCode.writeRef(), diagnostics.writeRef()
        );

        if (diagnostics) {
            const auto diagnosticsBlobContent = std::string(static_cast<const char*>(diagnostics->getBufferPointer()));
            Logger::debug(diagnosticsBlobContent);
        }

        if (SLANG_FAILED(entryPointCodeResult)) {
            return NB_FAIL("SlangCompiler", "Failed to compile Slang shader: failed to get bytecode for module \"" + path + "\".");
        }

        // TODO: Save .spv bytecode file for optimization

        const auto* entryPointData = static_cast<const std::uint32_t*>(entryPointCode->getBufferPointer());

        const std::size_t wordCount = entryPointCode->getBufferSize() / sizeof(std::uint32_t);

        std::vector bytecode(entryPointData, entryPointData + wordCount);

        // Push entry point

        slang::ProgramLayout* layout = linkedProgram->getLayout();

        slang::EntryPointReflection* entryPointReflection = layout->getEntryPointByIndex(0);

        ShaderStage shaderStage;
        NB_TRY_ASSIGN(shaderStage, toShaderStage(entryPointReflection->getStage()));

        binary.emplace_back(
            ShaderEntryPoint{
                .name     = entryPointReflection->getName(),
                .stage    = shaderStage,
                .bytecode = std::move(bytecode)
            }
        );
    }

    return Expected(binary);
}

} // namespace Noble
