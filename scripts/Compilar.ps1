[CmdletBinding()]
param(
    [string]$Compiler = 'C:\msys64\mingw64\bin\gcc.exe'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$source = Join-Path $root 'src'
$include = Join-Path $root 'include'
$build = Join-Path $root 'build'
$dll = Join-Path $build 'nvdaControllerClient.dll'
$destination = Join-Path $build 'PalavraSecreta.exe'
$expectedDll = '41160C1A1B2CF753D9FA51075EEF9DA0CA48415D59B1D0015AFFE5FCEA42285C'
$id = [Guid]::NewGuid().ToString('N').Substring(0,8)
$work = Join-Path ([IO.Path]::GetTempPath()) `
    "PalavraSecretaBuild_$id"
$locationChanged = $false
$completed = $false
try {
    Write-Host '===== COMPILACAO PALAVRA SECRETA ====='
    Write-Host (
        Get-Date -Format 'dd/MM/yyyy HH:mm:ss'
    )
    Write-Host "Projeto: $root"
    Write-Host "Compilador: $Compiler"
    if (-not (Test-Path -LiteralPath $Compiler)) {
        throw 'Compilador GCC nao localizado.'
    }
    $Compiler = (
        Resolve-Path -LiteralPath $Compiler
    ).Path
    $architecture = & $Compiler -dumpmachine
    if (
        $LASTEXITCODE -ne 0 -or
        $architecture -notmatch '^x86_64'
    ) {
        throw 'E necessario um compilador GCC x64.'
    }
    foreach ($folder in @($source, $include)) {
        if (-not (Test-Path -LiteralPath $folder -PathType Container)) {
            throw "Pasta inexistente: $folder"
        }
    }
    if (-not (Test-Path -LiteralPath $build -PathType Container)) {
        New-Item -ItemType Directory -Path $build | Out-Null
    }
    if (Test-Path -LiteralPath $dll) {
        if (-not (Test-Path -LiteralPath $dll -PathType Leaf)) {
            throw 'Caminho da biblioteca NVDA invalido.'
        }
        if ((Get-FileHash -LiteralPath $dll).Hash -ne $expectedDll) {
            throw 'Hash da biblioteca NVDA inesperado.'
        }
        Write-Host 'Biblioteca NVDA: presente e validada.'
    }
    else {
        Write-Host 'Biblioteca NVDA: ausente; compilacao independente.'
        Write-Host 'A comunicacao direta com NVDA requer a biblioteca adequada.'
    }
    if (Test-Path -LiteralPath $destination) {
        throw (
            'O executavel de destino ja existe. ' +
            'Salvaguarde-o antes de recompilar.'
        )
    }
    $modules = @(
        Get-ChildItem -LiteralPath $source `
            -Filter '*.c' -File |
        Sort-Object Name
    )
    if ($modules.Count -eq 0) {
        throw 'Nenhum modulo C localizado.'
    }
    New-Item -ItemType Directory `
        -Path $work |
        Out-Null
    Push-Location -LiteralPath $work
    $locationChanged = $true
    $objects = New-Object `
        'System.Collections.Generic.List[string]'
    $index = 0
    Write-Host "Modulos encontrados: $($modules.Count)"
    foreach ($module in $modules) {
        $index++
        $object = $module.BaseName + '.o'
        Write-Host (
            "[$index/$($modules.Count)] " +
            "A compilar $($module.Name)"
        )
        & $Compiler `
            '-std=c11' `
            '-Wall' `
            '-Wextra' `
            '-Werror' `
            '-I' $include `
            '-c' $module.FullName `
            '-o' $object
        if ($LASTEXITCODE -ne 0) {
            throw (
                "Falha de compilacao: " +
                $module.Name
            )
        }
        if (-not (Test-Path -LiteralPath $object)) {
            throw "Objeto nao criado: $object"
        }
        $objects.Add($object)
    }
    Write-Host '===== LIGACAO DOS MODULOS ====='
    $response = @(
        $objects.ToArray()
        '-o'
        'PalavraSecreta.exe'
        '-lbcrypt'
        '-luser32'
    )
    $encoding = New-Object `
        System.Text.UTF8Encoding($false)
    $responsePath = Join-Path $work 'link.rsp'
    [IO.File]::WriteAllLines(
        $responsePath,
        [string[]]$response,
        $encoding
    )
    & $Compiler '@link.rsp'
    if ($LASTEXITCODE -ne 0) {
        throw 'Falha na ligacao dos modulos.'
    }
    $candidate = Join-Path $work 'PalavraSecreta.exe'
    if (-not (Test-Path -LiteralPath $candidate)) {
        throw 'Executavel nao criado.'
    }
    $bytes = [IO.File]::ReadAllBytes($candidate)
    if (
        $bytes.Length -lt 64 -or
        $bytes[0] -ne 77 -or
        $bytes[1] -ne 90
    ) {
        throw 'Executavel com estrutura invalida.'
    }
    $offset = [BitConverter]::ToInt32($bytes,60)
    if (
        $offset -lt 0 -or
        $offset -gt ($bytes.Length - 6)
    ) {
        throw 'Cabecalho PE invalido.'
    }
    if (
        [BitConverter]::ToUInt32($bytes,$offset) `
            -ne 0x00004550
    ) {
        throw 'Assinatura PE invalida.'
    }
    if (
        [BitConverter]::ToUInt16($bytes,$offset + 4) `
            -ne 0x8664
    ) {
        throw 'Executavel nao corresponde a x64.'
    }
    $candidateHash = (
        Get-FileHash -LiteralPath $candidate
    ).Hash
    [IO.File]::Copy(
        $candidate,
        $destination,
        $false
    )
    $destinationHash = (
        Get-FileHash -LiteralPath $destination
    ).Hash
    if ($candidateHash -ne $destinationHash) {
        throw 'Falha de integridade do executavel.'
    }
    $completed = $true
    Write-Host '===== RESUMO DA COMPILACAO ====='
    Write-Host "Modulos compilados: $($objects.Count)"
    Write-Host "Executavel: $destination"
    Write-Host (
        "Tamanho: " +
        (Get-Item -LiteralPath $destination).Length +
        ' bytes'
    )
    Write-Host "SHA256: $destinationHash"
    Write-Host 'Arquitetura: x64'
    Write-Host 'COMPILACAO: OK'
}
finally {
    if ($locationChanged) {
        Pop-Location
    }
    if (
        $completed -and
        (Test-Path -LiteralPath $work)
    ) {
        Remove-Item -LiteralPath $work `
            -Recurse -Force
    }
    elseif (Test-Path -LiteralPath $work) {
        Write-Host "Diagnostico preservado em: $work"
    }
}
