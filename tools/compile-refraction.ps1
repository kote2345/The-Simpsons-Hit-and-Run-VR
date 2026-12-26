param([string]$VulkanSdk=$env:VULKAN_SDK)
$ErrorActionPreference='Stop'
$root=Join-Path $PSScriptRoot '../libs/pure3d/pddi/vulkan/shaders'
$binary=[IO.Path]::GetTempFileName()
try {
    foreach($variant in @('single','multiview')) {
        $options=@('-V', (Join-Path $root 'refract.frag'))
        if($variant -eq 'multiview') { $options+='-DENABLE_MULTIVIEW=1' }
        $name="refract_${variant}_spv"
        & "$VulkanSdk/Bin/glslangValidator.exe" @options -o $binary
        if($LASTEXITCODE) { throw 'Refraction shader compilation failed' }
        & "$VulkanSdk/Bin/spirv-val.exe" --target-env vulkan1.0 $binary
        if($LASTEXITCODE) { throw 'Invalid refraction SPIR-V' }
        & "$VulkanSdk/Bin/glslangValidator.exe" @options --vn $name -o "$root/$name.h"
        if($LASTEXITCODE) { throw 'Shader header generation failed' }
    }
} finally { Remove-Item $binary }
