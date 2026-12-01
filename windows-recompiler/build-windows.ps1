$ErrorActionPreference = "Stop"
python -m pip install --upgrade pyinstaller
pyinstaller --noconfirm --clean --paths .. --hidden-import tools.psp_prx_inspect --hidden-import tools.psp_prx_loader --onefile --windowed --name Ben10-3DS-Builder builder_gui.py
Write-Host "Executável único em dist\Ben10-3DS-Builder.exe"
