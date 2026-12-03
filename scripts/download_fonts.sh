#!/usr/bin/env bash
set -euo pipefail

OUT_DIR="${1:-assets/fonts}"
BASE_URL="https://raw.githubusercontent.com/google/fonts/main"
MANIFEST="${OUT_DIR}/FONT_LICENSES.md"

mkdir -p "${OUT_DIR}"

# Format: "subdir|Font-File.ttf|License-Path"
PIXEL_FONTS=(
  "ofl/pressstart2p|PressStart2P-Regular.ttf|ofl/pressstart2p/OFL.txt"
  "ofl/silkscreen|Silkscreen-Regular.ttf|ofl/silkscreen/OFL.txt"
  "ofl/silkscreen|Silkscreen-Bold.ttf|ofl/silkscreen/OFL.txt"
  "ofl/vt323|VT323-Regular.ttf|ofl/vt323/OFL.txt"
  "ofl/pixelifysans|PixelifySans%5Bwght%5D.ttf|ofl/pixelifysans/OFL.txt"
  "ofl/tiny5|Tiny5-Regular.ttf|ofl/tiny5/OFL.txt"
  "ofl/micro5|Micro5-Regular.ttf|ofl/micro5/OFL.txt"
)

SCIFI_FONTS=(
  "ofl/michroma|Michroma-Regular.ttf|ofl/michroma/OFL.txt"
  "ofl/orbitron|Orbitron%5Bwght%5D.ttf|ofl/orbitron/OFL.txt"
  "ofl/audiowide|Audiowide-Regular.ttf|ofl/audiowide/OFL.txt"
  "ofl/chakrapetch|ChakraPetch-Regular.ttf|ofl/chakrapetch/OFL.txt"
  "ofl/chakrapetch|ChakraPetch-Bold.ttf|ofl/chakrapetch/OFL.txt"
  "ofl/oxanium|Oxanium%5Bwght%5D.ttf|ofl/oxanium/OFL.txt"
)

TECHNO_FONTS=(
  "ofl/sharetechmono|ShareTechMono-Regular.ttf|ofl/sharetechmono/OFL.txt"
  "ofl/ibmplexmono|IBMPlexMono-Regular.ttf|ofl/ibmplexmono/OFL.txt"
  "ofl/ibmplexmono|IBMPlexMono-Bold.ttf|ofl/ibmplexmono/OFL.txt"
  "ofl/jetbrainsmono|JetBrainsMono%5Bwght%5D.ttf|ofl/jetbrainsmono/OFL.txt"
  "ofl/spacemono|SpaceMono-Regular.ttf|ofl/spacemono/OFL.txt"
  "ofl/spacemono|SpaceMono-Bold.ttf|ofl/spacemono/OFL.txt"
  "ofl/majormonodisplay|MajorMonoDisplay-Regular.ttf|ofl/majormonodisplay/OFL.txt"
)

NEOBRUTAL_FONTS=(
  "ofl/syne|Syne%5Bwght%5D.ttf|ofl/syne/OFL.txt"
  "ofl/archivoblack|ArchivoBlack-Regular.ttf|ofl/archivoblack/OFL.txt"
  "ofl/spacegrotesk|SpaceGrotesk%5Bwght%5D.ttf|ofl/spacegrotesk/OFL.txt"
  "ofl/bricolagegrotesque|BricolageGrotesque%5Bopsz%2Cwdth%2Cwght%5D.ttf|ofl/bricolagegrotesque/OFL.txt"
  "ofl/worksans|WorkSans%5Bwght%5D.ttf|ofl/worksans/OFL.txt"
)

MODERN_FONTS=(
  "ofl/ibmplexsans|IBMPlexSans%5Bwdth%2Cwght%5D.ttf|ofl/ibmplexsans/OFL.txt"
  "ofl/plusjakartasans|PlusJakartaSans%5Bwght%5D.ttf|ofl/plusjakartasans/OFL.txt"
  "ofl/outfit|Outfit%5Bwght%5D.ttf|ofl/outfit/OFL.txt"
  "ofl/urbanist|Urbanist%5Bwght%5D.ttf|ofl/urbanist/OFL.txt"
  "ofl/inter|Inter%5Bopsz%2Cwght%5D.ttf|ofl/inter/OFL.txt"
)

SERIF_FONTS=(
  "ofl/ebgaramond|EBGaramond%5Bwght%5D.ttf|ofl/ebgaramond/OFL.txt"
  "ofl/librebaskerville|LibreBaskerville-Regular.ttf|ofl/librebaskerville/OFL.txt"
  "ofl/cormorantgaramond|CormorantGaramond%5Bwght%5D.ttf|ofl/cormorantgaramond/OFL.txt"
  "ofl/bodonimoda|BodoniModa%5Bopsz%2Cwght%5D.ttf|ofl/bodonimoda/OFL.txt"
  "ofl/sourceserif4|SourceSerif4%5Bopsz%2Cwght%5D.ttf|ofl/sourceserif4/OFL.txt"
)

cat > "${MANIFEST}" <<'EOF'
# Font Assets & Open-Source Licenses

All fonts downloaded by `download_fonts.sh` are sourced from the official `google/fonts` repository under the **SIL Open Font License 1.1 (OFL-1.1)**, which permits free personal, educational, and commercial use, bundling in games/software, and modification (provided the fonts are not sold by themselves and copyright/license notices are retained).

| Group | Font File | Family Path | License |
| :--- | :--- | :--- | :--- |
EOF

download_group() {
  local group_name="$1"
  shift
  local items=("$@")
  local group_dir="${OUT_DIR}/${group_name}"
  mkdir -p "${group_dir}"

  echo "==> Downloading [${group_name}] fonts..."
  for entry in "${items[@]}"; do
    IFS='|' read -r repo_dir raw_file lic_path <<< "${entry}"
    # Decode URL-encoded brackets for clean local filenames
    local clean_file
    clean_file="$(printf '%b' "${raw_file//%/\\x}")"
    local family_slug="${repo_dir##*/}"

    local font_url="${BASE_URL}/${repo_dir}/${raw_file}"
    local lic_url="${BASE_URL}/${lic_path}"
    local dest_font="${group_dir}/${clean_file}"
    local dest_lic="${group_dir}/${family_slug}-OFL.txt"

    if curl -fsSL "${font_url}" -o "${dest_font}"; then
      echo "  [OK] ${group_name}/${clean_file}"
      curl -fsSL "${lic_url}" -o "${dest_lic}" || true
      echo "| \`${group_name}\` | \`${clean_file}\` | \`${repo_dir}\` | SIL OFL 1.1 (\`${family_slug}-OFL.txt\`) |" >> "${MANIFEST}"
    else
      echo "  [WARN] Failed to fetch ${font_url}" >&2
      rm -f "${dest_font}"
    fi
  done
}

download_group "pixel"     "${PIXEL_FONTS[@]}"
download_group "scifi"     "${SCIFI_FONTS[@]}"
download_group "techno"    "${TECHNO_FONTS[@]}"
download_group "neobrutal" "${NEOBRUTAL_FONTS[@]}"
download_group "modern"    "${MODERN_FONTS[@]}"
download_group "serif"     "${SERIF_FONTS[@]}"

echo ""
echo "Done! Fonts saved under '${OUT_DIR}' and license manifest written to '${MANIFEST}'."