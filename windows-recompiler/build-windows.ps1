$ErrorActionPreference = "Stop"
python -m pip install --upgrade pyinstaller
pyinstaller --noconfirm --clean --paths .. --onefile --windowed --name Ben10-3DS-Recompiler gui.py
pyinstaller --noconfirm --clean --paths .. --onefile --console --name Ben10-3DS-CLI recompiler.py
Write-Host "Executáveis em dist\\"
