#!/usr/bin/env bash
set -euo pipefail

raiz="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
id_app="br.com.Gadelha.GestorImoveis"
manifesto="$raiz/flatpak/$id_app.yml"
repositorio="$raiz/flatpak/repo"
construcao="$raiz/flatpak/build"

# Baixa uma única vez o ambiente Qt/KDE usado para construir o aplicativo.
flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
flatpak install --user -y flathub org.kde.Sdk//6.11 org.kde.Platform//6.11

# Compila, empacota no repositório local e instala a versão de teste.
flatpak-builder --user --install-deps-from=flathub --force-clean \
  --repo="$repositorio" "$construcao" "$manifesto"

# "--no-gpg-verify" é aceitável somente para este repositório local de testes.
flatpak --user remote-add --no-gpg-verify --if-not-exists gestor-imoveis-local \
  "file://$repositorio"
flatpak --user install --reinstall -y gestor-imoveis-local "$id_app"

echo
echo "Teste concluído. Abra pelo menu ou execute: flatpak run $id_app"
