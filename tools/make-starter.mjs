// Writes starter/cvexam/{cvexam.sln, Q1..Q3/Q?.vcxproj, Q?/main.cpp} with CRLF line endings.
// The zip (starter.zip) is made by tools/test-starter.ps1 and copied into the repo only when every check passes.
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = join(dirname(fileURLToPath(import.meta.url)), '..');
const dir = join(root, 'starter', 'cvexam');
const crlf = s => s.replace(/\r?\n/g, '\r\n');
const projects = [
  ['Q1', '6F1D2A10-1C11-4E4B-9A01-0000000000A1'],
  ['Q2', '6F1D2A10-1C11-4E4B-9A01-0000000000A2'],
  ['Q3', '6F1D2A10-1C11-4E4B-9A01-0000000000A3'],
];
const main = readFileSync(join(root, 'starter', 'main.cpp'), 'utf8');

const vcxproj = (name, guid) => `<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
    <ProjectConfiguration Include="Debug|x64"><Configuration>Debug</Configuration><Platform>x64</Platform></ProjectConfiguration>
    <ProjectConfiguration Include="Release|x64"><Configuration>Release</Configuration><Platform>x64</Platform></ProjectConfiguration>
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <VCProjectVersion>17.0</VCProjectVersion>
    <Keyword>Win32Proj</Keyword>
    <ProjectGuid>{${guid}}</ProjectGuid>
    <RootNamespace>${name}</RootNamespace>
    <WindowsTargetPlatformVersion>10.0</WindowsTargetPlatformVersion>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.Default.props" />
  <PropertyGroup Label="Configuration">
    <ConfigurationType>Application</ConfigurationType>
    <PlatformToolset>$(DefaultPlatformToolset)</PlatformToolset>
    <CharacterSet>Unicode</CharacterSet>
    <UseDebugLibraries Condition="'$(Configuration)'=='Debug'">true</UseDebugLibraries>
    <UseDebugLibraries Condition="'$(Configuration)'!='Debug'">false</UseDebugLibraries>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.props" />
  <ImportGroup Label="PropertySheets">
    <Import Project="$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
    <Import Project="..\\opencv.props" />
  </ImportGroup>
  <ItemDefinitionGroup>
    <ClCompile>
      <WarningLevel>Level3</WarningLevel>
      <SDLCheck>true</SDLCheck>
      <ConformanceMode>true</ConformanceMode>
    </ClCompile>
    <Link>
      <SubSystem>Console</SubSystem>
      <GenerateDebugInformation>true</GenerateDebugInformation>
    </Link>
  </ItemDefinitionGroup>
  <ItemGroup>
    <ClCompile Include="main.cpp" />
  </ItemGroup>
  <Import Project="$(VCTargetsPath)\\Microsoft.Cpp.targets" />
</Project>
`;

const CPP = '8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942';
const sln = `
Microsoft Visual Studio Solution File, Format Version 12.00
# Visual Studio Version 17
VisualStudioVersion = 17.0.31903.59
MinimumVisualStudioVersion = 10.0.40219.1
${projects.map(([n, g]) => `Project("{${CPP}}") = "${n}", "${n}\\${n}.vcxproj", "{${g}}"\nEndProject`).join('\n')}
Global
\tGlobalSection(SolutionConfigurationPlatforms) = preSolution
\t\tDebug|x64 = Debug|x64
\t\tRelease|x64 = Release|x64
\tEndGlobalSection
\tGlobalSection(ProjectConfigurationPlatforms) = postSolution
${projects.map(([, g]) => ['Debug', 'Release'].map(c => `\t\t{${g}}.${c}|x64.ActiveCfg = ${c}|x64\n\t\t{${g}}.${c}|x64.Build.0 = ${c}|x64`).join('\n')).join('\n')}
\tEndGlobalSection
\tGlobalSection(SolutionProperties) = preSolution
\t\tHideSolutionNode = FALSE
\tEndGlobalSection
EndGlobal
`;

for (const [n, g] of projects) {
  mkdirSync(join(dir, n), { recursive: true });
  writeFileSync(join(dir, n, `${n}.vcxproj`), crlf(vcxproj(n, g)));
  writeFileSync(join(dir, n, 'main.cpp'), crlf(main));
}
writeFileSync(join(dir, 'cvexam.sln'), String.fromCharCode(0xFEFF) + crlf(sln));   // VS writes .sln with a BOM
writeFileSync(join(dir, 'opencv.props'), crlf(readFileSync(join(dir, 'opencv.props'), 'utf8')));
console.log('make-starter: wrote', projects.map(p => p[0]).join(', '));
