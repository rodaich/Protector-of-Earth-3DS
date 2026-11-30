$ErrorActionPreference = "Stop"
python -m pip install --upgrade pyinstaller
pyinstaller --noconfirm --clean --paths .. --hidden-import tools.psp_prx_inspect --onefile --windowed --name Ben10-3DS-Builder builder_gui.py
pyinstaller --noconfirm --clean --paths .. --hidden-import tools.psp_prx_inspect --onefile --console --name Ben10-3DS-Builder-CLI ben10_builder.py
Write-Host "Executáveis em dist\"
