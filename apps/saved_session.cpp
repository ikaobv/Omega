#include "saved_session.h"

#if ION_SAVED_FILES

#include "apps_container.h"
#include "constant.h"
#include "global_preferences.h"
#include <apps/shared/continuous_function.h>
#include <apps/shared/double_pair_store.h>
#include <apps/shared/global_context.h>
#include <apps/shared/interval.h>
#include <apps/shared/sequence_store.h>
#include <apps/solver/equation.h>
#include <ion/keyboard_recorder.h>
#include <poincare/exception_checkpoint.h>
#include <algorithm>
#include <cmath>
#include <ion/rtc.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace Poincare;
using namespace Shared;
using Ion::Storage;

/* SessionText */

SessionText & SessionText::line(const char * key) {
  if (!m_text.empty()) {
    m_text += '\n';
  }
  m_text += key;
  return *this;
}

SessionText & SessionText::add(const char * text) {
  m_text += '\t';
  m_text += text;
  return *this;
}

SessionText & SessionText::add(int i) {
  char buffer[16];
  snprintf(buffer, sizeof(buffer), "%d", i);
  return add(buffer);
}

SessionText & SessionText::add(double d) {
  char buffer[40];
  snprintf(buffer, sizeof(buffer), "%.17g", d);
  return add(buffer);
}

void SessionText::addSeries(const char * key, const DoublePairStore * store, int series) {
  int numberOfPairs = store->numberOfPairsOfSeries(series);
  if (numberOfPairs == 0) {
    return;
  }
  line(key).add(series).add(numberOfPairs);
  for (int j = 0; j < numberOfPairs; j++) {
    add(store->get(series, 0, j)).add(store->get(series, 1, j));
  }
}

void SessionText::addInterval(const char * key, int index, Interval * interval) {
  Interval defaultInterval;
  Interval::IntervalParameters * parameters = interval->parameters();
  int numberOfElements = interval->numberOfElements();
  bool isDefault = interval->hasSameParameters(*defaultInterval.parameters()) && numberOfElements == defaultInterval.numberOfElements();
  for (int i = 0; isDefault && i < numberOfElements; i++) {
    isDefault = interval->element(i) == defaultInterval.element(i);
  }
  if (isDefault) {
    return;
  }
  // The user can also edit the elements one by one
  line(key).add(index).add(parameters->start()).add(parameters->end()).add(parameters->step()).add(numberOfElements);
  for (int i = 0; i < numberOfElements; i++) {
    add(interval->element(i));
  }
}

/* SessionLine */

SessionLine::SessionLine(const std::string & line) : m_next(1) {
  size_t i = 0;
  while (i <= line.size()) {
    size_t end = std::min(line.find('\t', i), line.size());
    m_fields.push_back(line.substr(i, end - i));
    i = end + 1;
  }
}

const char * SessionLine::readText() {
  return m_next < m_fields.size() ? m_fields[m_next++].c_str() : nullptr;
}

bool SessionLine::read(double * d, bool finite) {
  const char * text = readText();
  if (text == nullptr || text[0] == 0) {
    return false;
  }
  char * end;
  *d = strtod(text, &end);
  return *end == 0 && !std::isnan(*d) && (!finite || std::isfinite(*d));
}

bool SessionLine::read(int * i, int min, int max) {
  double d;
  if (!read(&d) || d < min || d > max || d != std::floor(d)) {
    return false;
  }
  *i = static_cast<int>(d);
  return true;
}

bool SessionLine::readSeries(DoublePairStore * store, int series) {
  int numberOfPairs;
  if (!read(&numberOfPairs, 1, DoublePairStore::k_maxNumberOfPairs)) {
    return false;
  }
  std::vector<double> values(2 * numberOfPairs);
  for (double & value : values) {
    if (!read(&value)) {
      return false;
    }
  }
  store->deleteAllPairsOfSeries(series);
  for (int j = 0; j < numberOfPairs; j++) {
    store->set(values[2 * j], series, 0, j);
    store->set(values[2 * j + 1], series, 1, j);
  }
  return true;
}

bool SessionLine::readInterval(Interval * interval) {
  double start, end, step;
  int numberOfElements;
  if (!read(&start) || !read(&end) || !read(&step) || !read(&numberOfElements, 0, Interval::k_maxNumberOfElements)) {
    return false;
  }
  std::vector<double> elements(numberOfElements);
  for (double & element : elements) {
    if (!read(&element)) {
      return false;
    }
  }
  Interval::IntervalParameters parameters;
  parameters.setStart(start);
  parameters.setEnd(end);
  parameters.setStep(step);
  interval->setParameters(parameters);
  interval->forceRecompute();
  while (interval->numberOfElements() > numberOfElements) {
    interval->deleteElementAtIndex(interval->numberOfElements() - 1);
  }
  for (int i = 0; i < numberOfElements; i++) {
    interval->setElement(i, elements[i]);
  }
  return true;
}

/* Expressions
 *
 * An error in Poincare, such as a full pool, jumps to the last checkpoint. The
 * destructors of what is between them aren't called: there must be none. */

typedef bool (*Action)(void * context);

static bool RunSafely(Action action, void * context) {
  ExceptionCheckpoint ecp;
  if (ExceptionRun(ecp)) {
    return action(context);
  }
  return false;
}

static Context * globalContext() {
  return AppsContainer::sharedAppsContainer()->globalContext();
}

static const char * const k_extensions[] = {Storage::expExtension, Storage::funcExtension, Storage::seqExtension, Storage::eqExtension};

struct RecordTexts {
  static constexpr int k_maxNumberOfTexts = 3;
  static constexpr size_t k_textSize = 8192; // More than any field can hold
  Storage::Record record;
  char texts[k_maxNumberOfTexts][k_textSize];
};

/* The record isn't saved if a text is too long for the buffer. The functions
 * that read a text leave the buffer empty in this case. */
static bool SerializeRecord(void * context) {
  RecordTexts * result = static_cast<RecordTexts *>(context);
  const char * name = result->record.fullName();
  constexpr size_t size = RecordTexts::k_textSize;
  if (Storage::FullNameHasExtension(name, Storage::expExtension, strlen(Storage::expExtension))) {
    Storage::Record::Data data = result->record.value();
    Expression e = Expression::ExpressionFromAddress(data.buffer, data.size);
    return !e.isUninitialized() && e.serialize(result->texts[0], size) < static_cast<int>(size) - 1;
  }
  if (Storage::FullNameHasExtension(name, Storage::seqExtension, strlen(Storage::seqExtension))) {
    Sequence sequence(result->record);
    sequence.text(result->texts[0], size);
    sequence.firstInitialConditionText(result->texts[1], size);
    sequence.secondInitialConditionText(result->texts[2], size);
    return true;
  }
  if (Storage::FullNameHasExtension(name, Storage::funcExtension, strlen(Storage::funcExtension))) {
    ContinuousFunction function(result->record);
    function.text(result->texts[0], size);
    return function.isEmpty() || result->texts[0][0] != 0;
  }
  Solver::Equation equation(result->record);
  equation.text(result->texts[0], size);
  return equation.isEmpty() || result->texts[0][0] != 0;
}

static bool SaveRecord(Storage::Record record, const char * extension, SessionText * text) {
  RecordTexts * texts = new RecordTexts();
  texts->record = record;
  bool success = RunSafely(SerializeRecord, texts);
  if (success) {
    std::string name = record.fullName();
    text->line(extension).add(name.substr(0, name.find(Storage::k_dotChar)).c_str());
    if (extension == Storage::funcExtension) {
      ContinuousFunction function(record);
      text->add(static_cast<uint16_t>(function.color())).add(function.isActive()).add(static_cast<int>(function.plotType()));
      text->add(static_cast<double>(function.tMin())).add(static_cast<double>(function.tMax())).add(function.displayDerivative());
    } else if (extension == Storage::seqExtension) {
      Sequence sequence(record);
      text->add(sequence.isActive()).add(static_cast<int>(sequence.type())).add(sequence.initialRank());
      text->add(texts->texts[1]).add(texts->texts[2]);
    }
    text->add(texts->texts[0]);
  }
  delete texts;
  return success;
}

/* The records are created in two steps: how the text of an expression is read
 * depends on the functions and the variables that exist. */

struct RecordLine {
  const char * extension;
  const char * name;
  int color;
  int active;
  int type;
  int initialRank;
  int displayDerivative;
  double tMin;
  double tMax;
  const char * texts[3];
  Storage::Record record;
};

static bool ReadRecord(SessionLine * line, RecordLine * result) {
  result->extension = nullptr;
  for (const char * extension : k_extensions) {
    if (line->is(extension)) {
      result->extension = extension;
    }
  }
  if (result->extension == nullptr) {
    return false;
  }
  const char * name = line->readText();
  if (name == nullptr || name[0] == 0 || strlen(name) >= SymbolAbstract::k_maxNameSize || strchr(name, Storage::k_dotChar) != nullptr) {
    return false;
  }
  result->name = name;
  if (result->extension == Storage::funcExtension) {
    if (Shared::Function::BaseNameCompliant(name) != Shared::Function::NameNotCompliantError::None
     || !line->read(&result->color, 0, UINT16_MAX) || !line->read(&result->active, 0, 1)
     || !line->read(&result->type, 0, static_cast<int>(ContinuousFunction::PlotType::EquationSurface))
     || !line->read(&result->tMin, false) || !line->read(&result->tMax, false) || !line->read(&result->displayDerivative, 0, 1)) {
      return false;
    }
  } else if (result->extension == Storage::seqExtension) {
    if (strlen(name) != 1 || strchr("uvw", name[0]) == nullptr
     || !line->read(&result->active, 0, 1) || !line->read(&result->type, 0, static_cast<int>(Sequence::Type::DoubleRecurrence))
     || !line->read(&result->initialRank, 0, UINT8_MAX)) {
      return false;
    }
    result->texts[1] = line->readText();
    result->texts[2] = line->readText();
  } else if (result->extension == Storage::eqExtension && (strlen(name) != 2 || name[0] != 'e' || name[1] < '0' || name[1] > '5')) {
    return false;
  }
  result->texts[0] = line->readText();
  return result->texts[0] != nullptr;
}

static Storage::Record RecordWithSameName(const RecordLine * line) {
  /* A variable, a function and a sequence can't share their name. The names of
   * the equations are never seen. */
  bool isEquation = line->extension == Storage::eqExtension;
  static_assert(sizeof(k_extensions) / sizeof(k_extensions[0]) == 4, "The equations must be the last ones");
  return Storage::sharedStorage()->recordBaseNamedWithExtensions(line->name, isEquation ? k_extensions + 3 : k_extensions, isEquation ? 1 : 3);
}

static bool CreateRecord(RecordLine * line) {
  Storage * storage = Storage::sharedStorage();
  RecordWithSameName(line).destroy(); // Created in exam mode
  Storage::Record::ErrorStatus error;
  if (line->extension == Storage::funcExtension) {
    ContinuousFunction::NewModel(&error, line->name);
  } else if (line->extension == Storage::seqExtension) {
    error = SequenceStore::AddEmptyModelNamed(line->name);
  } else {
    error = storage->createRecordWithExtension(line->name, line->extension, nullptr, 0);
  }
  line->record = storage->recordBaseNamedWithExtension(line->name, line->extension);
  return error == Storage::Record::ErrorStatus::None;
}

static bool FillRecord(void * context) {
  RecordLine * line = static_cast<RecordLine *>(context);
  constexpr Storage::Record::ErrorStatus none = Storage::Record::ErrorStatus::None;
  const char * text = line->texts[0];
  if (Storage::sharedStorage()->recordBaseNamedWithExtension(line->name, line->extension).isNull()) {
    return false; // Replaced by a later line with the same name
  }
  if (line->extension == Storage::expExtension) {
    Expression e = Expression::Parse(text, globalContext());
    return !e.isUninitialized() && line->record.setValue({.buffer = e.addressInPool(), .size = e.size()}) == none;
  }
  if (line->extension == Storage::eqExtension) {
    Solver::Equation equation(line->record);
    return equation.setContent(text, globalContext()) == none && equation.isEmpty() == (text[0] == 0);
  }
  if (line->extension == Storage::seqExtension) {
    Sequence sequence(line->record);
    sequence.setType(static_cast<Sequence::Type>(line->type));
    sequence.setInitialRank(line->initialRank);
    sequence.setActive(line->active);
    return sequence.setContent(text, globalContext()) == none
      && sequence.setFirstInitialConditionContent(line->texts[1], globalContext()) == none
      && sequence.setSecondInitialConditionContent(line->texts[2], globalContext()) == none;
  }
  ContinuousFunction function(line->record);
  function.setColor(KDColor::RGB16(line->color));
  ContinuousFunction::PlotType type = static_cast<ContinuousFunction::PlotType>(line->type);
  function.setPlotType(type, Preferences::sharedPreferences()->angleUnit(), globalContext());
  bool canBeInfinite = type == ContinuousFunction::PlotType::Cartesian || ContinuousFunction::IsSurfaceType(type);
  if (line->tMin <= line->tMax && (canBeInfinite || (std::isfinite(line->tMin) && std::isfinite(line->tMax)))) {
    function.setTMin(line->tMin);
    function.setTMax(line->tMax);
  }
  function.setDisplayDerivative(line->displayDerivative);
  function.setActive(line->active);
  return function.setContent(text, globalContext()) == none && function.isEmpty() == (text[0] == 0);
}

/* SavedSession */

static constexpr const char * k_fileName = "session.txt";
static constexpr const char * k_loadingFileName = "session.loading";
static constexpr const char * k_backupFileName = "session.old";

SavedSession * SavedSession::sharedSavedSession() {
  static SavedSession savedSession;
  return &savedSession;
}

struct Setting {
  const char * key;
  int max;
  int (*get)();
  void (*set)(int value);
};

#define PREFERENCE(key, max, getter, setter, Type) \
  {key, max, []() { return static_cast<int>(Preferences::sharedPreferences()->getter()); }, [](int value) { Preferences::sharedPreferences()->setter(static_cast<Type>(value)); }}

static const Setting k_settings[] = {
  PREFERENCE("angle-unit", 2, angleUnit, setAngleUnit, Preferences::AngleUnit),
  PREFERENCE("result-format", 2, displayMode, setDisplayMode, Preferences::PrintFloatMode),
  PREFERENCE("significant-digits", PrintFloat::k_numberOfStoredSignificantDigits, numberOfSignificantDigits, setNumberOfSignificantDigits, uint8_t),
  PREFERENCE("edition-mode", 1, editionMode, setEditionMode, Preferences::EditionMode),
  PREFERENCE("complex-format", 2, complexFormat, setComplexFormat, Preferences::ComplexFormat),
  PREFERENCE("multiplication-symbol", 3, symbolOfMultiplication, setSymbolMultiplication, Preferences::SymbolMultiplication),
  PREFERENCE("function-symbol", 2, symbolOfFunction, setSymbolOfFunction, Preferences::SymbolFunction),
  PREFERENCE("python-font", 1, pythonFont, setPythonFont, Preferences::PythonFont),
  {"small-font", 1,
    []() { return static_cast<int>(GlobalPreferences::sharedGlobalPreferences()->font() == KDFont::SmallFont); },
    [](int value) { GlobalPreferences::sharedGlobalPreferences()->setFont(value ? KDFont::SmallFont : KDFont::LargeFont); }},
  {"dark-mode", 1,
    []() { return static_cast<int>(Palette::isDark()); },
    [](int value) { AppsContainer::sharedAppsContainer()->setDarkMode(value); }},
  {"clock", 1,
    []() { return static_cast<int>(Ion::RTC::mode() != Ion::RTC::Mode::Disabled); },
    [](int value) { Ion::RTC::setMode(value ? Ion::RTC::Mode::HSE : Ion::RTC::Mode::Disabled); }},
  {"invert-colors", 1,
    []() { return static_cast<int>(KDIonContext::sharedContext()->invertEnabled); },
    [](int value) { KDIonContext::sharedContext()->invertEnabled = value; }},
  {"magnify", 1,
    []() { return static_cast<int>(KDIonContext::sharedContext()->zoomEnabled); },
    [](int value) { KDIonContext::sharedContext()->zoomEnabled = value; }},
  {"gamma", 1,
    []() { return static_cast<int>(KDIonContext::sharedContext()->gammaEnabled); },
    [](int value) { KDIonContext::sharedContext()->gammaEnabled = value; }}
};

void SavedSession::saveSettings(SessionText * text) const {
  for (const Setting & setting : k_settings) {
    text->line(setting.key).add(setting.get());
  }
  if (Ion::RTC::clockOffset() != 0) {
    text->line("clock-offset").add(Ion::RTC::clockOffset());
  }
  int red, green, blue;
  KDIonContext::sharedContext()->gamma.gamma(red, green, blue);
  text->line("gamma-levels").add(red).add(green).add(blue);
  GlobalPreferences * preferences = GlobalPreferences::sharedGlobalPreferences();
  int language = static_cast<int>(preferences->language());
  // Otherwise, keep following the language of the console
  if (language != m_systemLanguage) {
    text->line("language").add(I18n::LanguageISO6391Codes[language]);
  }
  if (language != m_systemLanguage || preferences->country() != I18n::DefaultCountryForLanguage[language]) {
    text->line("country").add(static_cast<int>(preferences->country()));
  }
}

bool SavedSession::restoreSetting(SessionLine * line) const {
  for (const Setting & setting : k_settings) {
    if (line->is(setting.key)) {
      int value;
      int min = strcmp(setting.key, "significant-digits") == 0;
      if (!line->read(&value, min, setting.max)) {
        return false;
      }
      setting.set(value);
      return true;
    }
  }
  GlobalPreferences * preferences = GlobalPreferences::sharedGlobalPreferences();
  if (line->is("gamma-levels")) {
    int levels[3];
    for (int & level : levels) {
      if (!line->read(&level, -100, 100)) {
        return false;
      }
    }
    KDIonContext::sharedContext()->gamma.setGamma(levels[0], levels[1], levels[2]);
    return true;
  }
  if (line->is("clock-offset")) {
    int offset;
    if (!line->read(&offset, -INT_MAX, INT_MAX)) {
      return false;
    }
    Ion::RTC::setClockOffset(offset);
    return true;
  }
  if (line->is("language")) {
    const char * code = line->readText();
    for (int i = 0; code != nullptr && i < I18n::NumberOfLanguages; i++) {
      if (strcmp(code, I18n::LanguageISO6391Codes[i]) == 0) {
        preferences->setLanguage(static_cast<I18n::Language>(i));
        return true;
      }
    }
    return false;
  }
  int country;
  if (line->is("country") && line->read(&country, 0, I18n::NumberOfCountries - 1)) {
    preferences->setCountry(static_cast<I18n::Country>(country));
    return true;
  }
  return false;
}

static void SaveSnapshots(AppsContainer * container, SessionText * text) {
  for (int i = 0; i < container->numberOfApps(); i++) {
    container->appSnapshotAtIndex(i)->save(text);
  }
}

uint32_t SavedSession::checksum() const {
  // The text of the expressions takes longer to compute: use their records
  SessionText text;
  saveSettings(&text);
  SaveSnapshots(m_container, &text);
  uint32_t result = Ion::crc32Byte(reinterpret_cast<const uint8_t *>(text.text().data()), text.text().size());
  Storage * storage = Storage::sharedStorage();
  for (const char * extension : k_extensions) {
    int n = storage->numberOfRecordsWithExtension(extension);
    for (int i = 0; i < n; i++) {
      uint32_t values[2] = {result, storage->recordWithExtensionAtIndex(extension, i).checksum()};
      result = Ion::crc32Word(values, 2);
    }
  }
  return result;
}

bool SavedSession::restore(const std::string & text) {
  SessionLine line(text);
  if (restoreSetting(&line)) {
    return true;
  }
  for (int i = 0; i < m_container->numberOfApps(); i++) {
    if (m_container->appSnapshotAtIndex(i)->restore(&line)) {
      return true;
    }
  }
  return false;
}

void SavedSession::load(AppsContainer * container) {
  if (m_container == nullptr) {
    m_systemLanguage = static_cast<int>(GlobalPreferences::sharedGlobalPreferences()->language());
  }
  m_container = container;
  m_otherLines.clear();
  m_lastSaveFailed = false;
  SavedFiles::RecoverTemporaryFiles(SavedFiles::PathOf(""));
  std::string path = SavedFiles::PathOf(k_fileName);
  std::string loadingPath = SavedFiles::PathOf(k_loadingFileName);
  if (SavedFiles::Exists(loadingPath)) {
    /* Loading this file has crashed. Start without it: otherwise, the
     * application could never be opened again. */
    remove(SavedFiles::PathOf(k_backupFileName).c_str());
    rename(loadingPath.c_str(), SavedFiles::PathOf(k_backupFileName).c_str());
  }
  std::string text;
  constexpr size_t k_maxSize = 1 << 20;
  bool isRead = SavedFiles::Read(path, k_maxSize, &text);
  m_mustKeepFile = !isRead && SavedFiles::Exists(path);
  bool isLoading = isRead && rename(path.c_str(), loadingPath.c_str()) == 0;

  std::vector<std::string> lines;
  size_t i = 0;
  while (i < text.size()) {
    size_t end = std::min(text.find('\n', i), text.size());
    std::string line = text.substr(i, end - i);
    size_t j = 0;
    size_t length = 1;
    while (j < line.size() && length > 0) {
      length = SavedFiles::LengthOfUTF8Character(line, j);
      j += length;
    }
    if (length > 0 && !line.empty()) {
      lines.push_back(line);
    }
    i = end + 1;
  }

  // The fields of the records point to these
  std::vector<SessionLine> recordLines;
  recordLines.reserve(lines.size());
  std::vector<RecordLine> records;
  std::vector<size_t> indexes;
  for (size_t k = 0; k < lines.size(); k++) {
    recordLines.push_back(SessionLine(lines[k]));
    RecordLine record = {};
    if (ReadRecord(&recordLines.back(), &record)) {
      if (CreateRecord(&record)) {
        records.push_back(record);
        indexes.push_back(k);
      } else {
        m_otherLines.push_back(lines[k]);
      }
    } else if (!restore(lines[k])) {
      m_otherLines.push_back(lines[k]);
    }
  }
  for (size_t k = 0; k < records.size(); k++) {
    if (!RunSafely(FillRecord, &records[k])) {
      Storage::sharedStorage()->destroyRecordWithBaseNameAndExtension(records[k].name, records[k].extension);
      m_otherLines.push_back(lines[indexes[k]]);
    }
  }
  KDIonContext::sharedContext()->updatePostProcessingEffects();

  if (isLoading) {
    rename(loadingPath.c_str(), path.c_str());
  }
  m_tracker.didSave(checksum());
}

bool SavedSession::save() {
  if (m_isPaused || m_container == nullptr) {
    return true;
  }
  uint32_t currentChecksum = checksum();
  if (!m_lastSaveFailed && !m_tracker.hasChanged(currentChecksum)) {
    return true;
  }
  Ion::Keyboard::Recorder recorder; // Writing takes a while
  SessionText text;
  saveSettings(&text);
  SaveSnapshots(m_container, &text);
  bool success = true;
  Storage * storage = Storage::sharedStorage();
  for (const char * extension : k_extensions) {
    int n = storage->numberOfRecordsWithExtension(extension);
    for (int i = 0; i < n; i++) {
      success = SaveRecord(storage->recordWithExtensionAtIndex(extension, i), extension, &text) && success;
    }
  }
  std::string file = text.text() + "\n";
  for (const std::string & line : m_otherLines) {
    SessionLine sessionLine(line);
    RecordLine record = {};
    // Unless the user has created another one with this name
    if (!ReadRecord(&sessionLine, &record) || RecordWithSameName(&record).isNull()) {
      file += line + "\n";
    }
  }
  SavedFiles::CreateDirectories(SavedFiles::PathOf(""));
  std::string path = SavedFiles::PathOf(k_fileName);
  if (m_mustKeepFile) {
    // It couldn't be read
    remove(SavedFiles::PathOf(k_backupFileName).c_str());
    rename(path.c_str(), SavedFiles::PathOf(k_backupFileName).c_str());
    m_mustKeepFile = false;
  }
  success = SavedFiles::Write(path, file) && success;
  m_lastSaveFailed = !success;
  m_tracker.didSave(currentChecksum);
  return success;
}

#endif
