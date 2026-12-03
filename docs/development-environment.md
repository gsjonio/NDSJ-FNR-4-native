# Ambiente Python do projeto

O ambiente dedicado é `.venv/`, gerenciado por Poetry. A versão validada nesta máquina é CPython 3.13.17 x64, pacote `python` do NuGet publicado pela Python Software Foundation. Esse canal é documentado para ferramentas de build do Windows. [Documentação do Python](https://docs.python.org/3/using/windows.html#the-nuget-org-packages).

Poetry 2.2.1 foi instalado em `local/poetry-env/`. `poetry.toml` seleciona venv dentro do projeto. `pyproject.toml` declara Python 3.11+ e modo de ferramentas. As rotinas atuais usam a biblioteca padrão.

## Uso neste checkout

Na raiz do projeto, adicione o Poetry local ao PATH da sessão.

```powershell
$env:Path = (Join-Path (Get-Location) 'local/poetry-env/Scripts') + [IO.Path]::PathSeparator + $env:Path
poetry env info --path
poetry install
poetry run python --version
poetry run python tools/inspect_disc.py 'caminho/para/disco.iso' --seven-zip 'caminho/para/7z.exe'
```

`poetry env info --path` deve apontar para a pasta `.venv` deste checkout. O interpretador pode ser confirmado com `poetry run python -c "import sys; print(sys.executable); print(sys.base_prefix)"`.

## Preparação reproduzível

Os comandos abaixo preparam um checkout novo no Windows x64. A distribuição CPython permanece em `local/toolchains/`. A assinatura Authenticode do executável foi conferida localmente como válida, emitida para Python Software Foundation. O arquivo `tools/LICENSE.txt` contém a licença PSF e os avisos dos componentes.

```powershell
New-Item -ItemType Directory -Force local/toolchains | Out-Null
Invoke-WebRequest https://api.nuget.org/v3-flatcontainer/python/3.13.17/python.3.13.17.nupkg -OutFile local/toolchains/python.3.13.17.nupkg
Get-FileHash local/toolchains/python.3.13.17.nupkg -Algorithm SHA256
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::ExtractToDirectory((Resolve-Path local/toolchains/python.3.13.17.nupkg).Path, (Join-Path (Resolve-Path local/toolchains).Path 'python.3.13.17'))
Get-AuthenticodeSignature local/toolchains/python.3.13.17/tools/python.exe
& ./local/toolchains/python.3.13.17/tools/python.exe -m venv .venv
& ./local/toolchains/python.3.13.17/tools/python.exe -m venv local/poetry-env
& ./local/poetry-env/Scripts/python.exe -m pip install poetry==2.2.1
& ./local/poetry-env/Scripts/poetry.exe install
```

SHA-256 observado para o pacote baixado nesta rodada, `dce409744b088f94c6e37ba41f8100c384c27e029e843237364c602d30d475e5`. Esse valor identifica o download observado.

Em uma máquina com CPython independente e Poetry já disponíveis, pode-se selecionar o executável desejado com `poetry env use 'caminho/para/python.exe'` e executar `poetry install`.

## Validação

```powershell
poetry check --lock
$env:CI = '1'
$env:PYTHONIOENCODING = 'utf-8'
poetry run python local/ps3recomp/tools/test_ppu_lift.py
if ($LASTEXITCODE -ne 0) { throw 'PPU conformance test failed' }
```

O teste depende do checkout do candidato na revisão fixada pela [auditoria](ps3recomp-audit.md) e do compilador descrito nela.

O ambiente restrito do agente exigiu diretórios locais para configuração e cache do Poetry ao ler o inventário. Nessas condições, foram usadas as variáveis abaixo na sessão de validação.

```powershell
$env:POETRY_CONFIG_DIR = Join-Path (Get-Location) 'local/poetry-config'
$env:POETRY_CACHE_DIR = Join-Path (Get-Location) 'local/poetry-cache'
```
