#include <quiz.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include "../payload.h"

using std::string;

namespace QR {

static string part(char type, const string & content, size_t partSize, int index) {
  int numberOfParts = (content.size() + partSize - 1) / partSize;
  char header[20];
  snprintf(header, sizeof(header), "DI1%c%08X%02X%02X", type, static_cast<unsigned int>(Payload::CRC32(content.data(), content.size())), index, numberOfParts);
  return header + content.substr(index * partSize, partSize);
}

static Payload::Status add(Payload * payload, const string & code) {
  return payload->add(code.data(), code.size());
}

QUIZ_CASE(qr_payload_crc) {
  quiz_assert(Payload::CRC32("123456789", 9) == 0xCBF43926);
}

QUIZ_CASE(qr_payload_parts_in_any_order) {
  static Payload payload;
  const string script = "def f(x):\n\treturn x**2\nprint(f(3))\n";
  const string content = "Mi-Script.py\n" + script;
  const int orders[][5] = {{0, 1, 2, 3, 4}, {4, 3, 2, 1, 0}, {2, 4, 0, 3, 1}, {3, 4, 1, 0, 2}};
  for (const int * order : orders) {
    payload.reset();
    for (int i = 0; i < 5; i++) {
      quiz_assert(payload.numberOfReadParts() == i);
      quiz_assert(add(&payload, part('P', content, 10, order[i])) == (i < 4 ? Payload::Status::NewPart : Payload::Status::Complete));
      if (i < 4) {
        quiz_assert(add(&payload, part('P', content, 10, order[i])) == Payload::Status::AlreadyKnown);
      }
    }
    quiz_assert(payload.type() == Payload::Type::Python);
    quiz_assert(strcmp(payload.name(), "mi_script") == 0);
    quiz_assert(string(payload.text()) == "def f(x):\n  return x**2\nprint(f(3))\n");
    quiz_assert(payload.textLength() == strlen(payload.text()));
    const char * record = payload.scriptRecord(1);
    quiz_assert(record[0] == 1 && record + 1 == payload.text());
  }
}

QUIZ_CASE(qr_payload_errors) {
  static Payload payload;
  payload.reset();
  string damaged = part('L', "\\frac{1}{2}", 100, 0);
  damaged.back() = ')';
  quiz_assert(add(&payload, damaged) == Payload::Status::Corrupted);
  quiz_assert(payload.numberOfParts() == 0);
  // The parts of something else replace the previous ones
  quiz_assert(add(&payload, part('P', "a\nprint(1)", 5, 0)) == Payload::Status::NewPart);
  quiz_assert(add(&payload, part('L', "\\frac{1}{2}", 100, 0)) == Payload::Status::Complete);
  quiz_assert(strcmp(payload.text(), "\\frac{1}{2}") == 0);
  // Too long, whatever comes first
  const string content(200 * 200, '1');
  quiz_assert(add(&payload, part('P', content, 200, 199)) == Payload::Status::NewPart);
  quiz_assert(add(&payload, part('P', content, 200, 0)) == Payload::Status::TooLong);
  quiz_assert(add(&payload, part('P', content, 200, 150)) == Payload::Status::TooLong);
  // Up to the limit
  const string largest = "n\n" + string(Payload::k_maxSize - 2, '1');
  Payload::Status status = Payload::Status::NewPart;
  for (int i = 0; i * 100 < static_cast<int>(largest.size()); i++) {
    status = add(&payload, part('P', largest, 100, i));
  }
  quiz_assert(status == Payload::Status::Complete || largest.size() > 100 * 255);
  quiz_assert(payload.textLength() == Payload::k_maxSize - 2);
}

QUIZ_CASE(qr_payload_other_codes) {
  static Payload payload;
  payload.reset();
  quiz_assert(add(&payload, "\\sqrt{2}") == Payload::Status::Complete && payload.type() == Payload::Type::Latex);
  quiz_assert(add(&payload, "x^2+1") == Payload::Status::Complete && payload.type() == Payload::Type::Latex);
  quiz_assert(add(&payload, "print(\"a\\n\")") == Payload::Status::Complete && payload.type() == Payload::Type::Python);
  quiz_assert(payload.name()[0] == 0);
  quiz_assert(add(&payload, "a=1\nb=2") == Payload::Status::Complete && payload.type() == Payload::Type::Python);
  quiz_assert(add(&payload, "DI1L") == Payload::Status::Complete && payload.type() == Payload::Type::Latex);
}

}
