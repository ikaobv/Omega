#include <escher/palette.h>
#include <assert.h>

#define DEFINE_CONSTANT_COLOR(name) constexpr KDColor Palette::name;
PALETTE_CONSTANT_COLORS(DEFINE_CONSTANT_COLOR)
#undef DEFINE_CONSTANT_COLOR
constexpr KDColor Palette::Cyan;
constexpr KDColor Palette::DataColor[];
constexpr KDColor Palette::DataColorLight[];

#define DEFINE_THEME_COLOR(name, light, dark) KDColor Palette::name = KDColor::RGB24(light);
PALETTE_THEME_COLORS(DEFINE_THEME_COLOR)
#undef DEFINE_THEME_COLOR

// In the order of the types of atoms
#define ATOM_COLORS {AtomUnknown, AtomAlkaliMetal, AtomAlkaliEarthMetal, AtomLanthanide, AtomActinide, AtomTransitionMetal, \
  AtomPostTransitionMetal, AtomMetalloid, AtomHalogen, AtomReactiveNonmetal, AtomNobleGas}

KDColor Palette::AtomColor[] = ATOM_COLORS;
bool Palette::s_isDark = false;

void Palette::setDark(bool isDark) {
  s_isDark = isDark;
#define SET_THEME_COLOR(name, light, dark) name = KDColor::RGB24(isDark ? dark : light);
  PALETTE_THEME_COLORS(SET_THEME_COLOR)
#undef SET_THEME_COLOR
  const KDColor atomColors[] = ATOM_COLORS;
  static_assert(sizeof(atomColors) == sizeof(AtomColor), "Some colors of atoms are missing");
  for (size_t i = 0; i < sizeof(AtomColor) / sizeof(KDColor); i++) {
    AtomColor[i] = atomColors[i];
  }
}

KDColor Palette::nextDataColor(int * colorIndex) {
  size_t nbOfColors = numberOfDataColors();
  assert(*colorIndex < nbOfColors);
  KDColor c = DataColor[*colorIndex];
  *colorIndex = (*colorIndex + 1) % nbOfColors;
  return c;
}
