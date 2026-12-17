// Keyboard queue, key processing, keyboard bus decoder.

#include "fakes.h"
#include "m9/hw/keyboard_i2c.h"
#include "m9/input/event_queue.h"
#include "m9/input/key_processor.h"
#include "test_framework.h"

using namespace m9;
using namespace m9::input;

TEST(ring_queue_fifo_and_overflow) {
  RingQueue<int, 3> q;
  CHECK(q.empty());
  CHECK(q.push(1));
  CHECK(q.push(2));
  CHECK(q.push(3));
  CHECK(q.full());
  CHECK(!q.push(4));
  CHECK_EQ(q.dropped(), 1u);
  int v = 0;
  CHECK(q.pop(v) && v == 1);
  CHECK(q.push(5));  // wraps around
  CHECK(q.pop(v) && v == 2);
  CHECK(q.pop(v) && v == 3);
  CHECK(q.pop(v) && v == 5);
  CHECK(!q.pop(v));
}

static KeyEvent press(KeyProcessor& kp, std::uint8_t code) {
  auto e = kp.process(RawKey{code, true});
  return e ? *e : KeyEvent{};
}

TEST(key_processor_plain_and_special) {
  KeyProcessor kp;
  CHECK(press(kp, 'a') == (KeyEvent{KeyCode::Char, 'a'}));
  CHECK(press(kp, raw::kEnter) == (KeyEvent{KeyCode::Enter, 0}));
  CHECK(press(kp, raw::kUp) == (KeyEvent{KeyCode::Up, 0}));
  CHECK(!kp.process(RawKey{'a', false}).has_value());  // releases are ignored
  CHECK(!kp.process(RawKey{0xF0, true}).has_value());  // unknown codes are ignored
}

TEST(key_processor_shift_is_one_shot_then_locks) {
  KeyProcessor kp;
  press(kp, raw::kShift);
  CHECK_EQ(press(kp, 'a').ch, 'A');
  CHECK_EQ(press(kp, 'b').ch, 'b');  // one shot consumed
  press(kp, raw::kShift);
  press(kp, raw::kShift);  // double tap locks
  CHECK(kp.shift() == KeyProcessor::ModState::Locked);
  CHECK_EQ(press(kp, 'c').ch, 'C');
  CHECK_EQ(press(kp, 'd').ch, 'D');
  press(kp, raw::kShift);  // third tap unlocks
  CHECK_EQ(press(kp, 'e').ch, 'e');
}

TEST(key_processor_fn_layer) {
  KeyProcessor kp;
  press(kp, raw::kFn);
  CHECK_EQ(press(kp, 'q').ch, '1');
  CHECK_EQ(press(kp, 'q').ch, 'q');
  press(kp, raw::kFn);
  CHECK_EQ(press(kp, 'x').ch, '?');
  CHECK_EQ(KeyProcessor::fnLayer('3'), 0);  // unmapped keys pass through
  press(kp, raw::kFn);
  CHECK_EQ(press(kp, '3').ch, '3');
}

TEST(keyboard_decoder_bytes) {
  RawKey k;
  CHECK(!hw::decodeKeyboardByte(0x00, k));
  CHECK(hw::decodeKeyboardByte('h', k) && k.code == 'h');
  CHECK(hw::decodeKeyboardByte('H', k) && k.code == 'H');
  CHECK(hw::decodeKeyboardByte(0x0D, k) && k.code == raw::kEnter);
  CHECK(hw::decodeKeyboardByte(0x08, k) && k.code == raw::kBackspace);
  CHECK(hw::decodeKeyboardByte(0x89, k) && k.code == raw::kBackspace);
  CHECK(hw::decodeKeyboardByte(0x82, k) && k.code == raw::kEscape);  // Home goes back
  CHECK(hw::decodeKeyboardByte(0xB4, k) && k.code == raw::kLeft);
  CHECK(hw::decodeKeyboardByte(0xB5, k) && k.code == raw::kUp);
  CHECK(hw::decodeKeyboardByte(0xB6, k) && k.code == raw::kDown);
  CHECK(hw::decodeKeyboardByte(0xB7, k) && k.code == raw::kRight);
  // Keys without a function, and 0xFF from a floating bus, are ignored. The
  // chip's 0x81 must not turn into raw::kFn, which has the same value.
  for (int b : {0x81, 0x83, 0x84, 0x85, 0x86, 0x87, 0x88, 0xFF}) {
    CHECK(!hw::decodeKeyboardByte(static_cast<std::uint8_t>(b), k));
  }
}

TEST(i2c_keyboard_finds_both_board_versions) {
  for (std::uint8_t address : {hw::kKeyboardAddressV1, hw::kKeyboardAddressV2}) {
    m9test::FakeKeyboardChip chip(address);
    hw::I2cKeyboard kb(chip);
    CHECK(!kb.ready());
    CHECK(kb.begin());
    CHECK_EQ(kb.address(), address);
    CHECK(chip.written == (std::vector<std::uint8_t>{0x03, 0x02, 0xBC}));  // 700 ms
  }
}

TEST(i2c_keyboard_missing_then_found) {
  m9test::FakeKeyboardChip chip(hw::kKeyboardAddressV1);
  hw::I2cKeyboard kb(chip);
  chip.fail = true;
  CHECK(!kb.begin());
  kb.notifyKeyPress();
  RawKey k;
  CHECK(!kb.poll(k));
  CHECK_EQ(chip.reads, 0);  // never reads from a chip it has not found
  chip.fail = false;
  CHECK(kb.begin());
  CHECK(kb.ready());
}

TEST(i2c_keyboard_one_key_per_press) {
  m9test::FakeKeyboardChip chip(hw::kKeyboardAddressV2);
  hw::I2cKeyboard kb(chip);
  CHECK(kb.begin());
  RawKey k;
  chip.key = 'h';
  CHECK(!kb.poll(k));  // no INT edge yet
  CHECK_EQ(chip.reads, 0);
  kb.notifyKeyPress();
  CHECK(kb.poll(k) && k.code == 'h');
  CHECK(!kb.poll(k));  // the register still holds 'h'; it must not repeat
  kb.notifyKeyPress();
  CHECK(kb.poll(k) && k.code == 'h');  // a second press of the same key counts
}

TEST(i2c_keyboard_retries_bus_errors_then_gives_up) {
  m9test::FakeKeyboardChip chip(hw::kKeyboardAddressV1);
  hw::I2cKeyboard kb(chip);
  CHECK(kb.begin());
  RawKey k;
  chip.key = 'a';
  chip.fail = true;
  kb.notifyKeyPress();
  CHECK(!kb.poll(k));
  chip.fail = false;
  CHECK(kb.poll(k) && k.code == 'a');  // one glitch does not lose the key
  chip.fail = true;
  kb.notifyKeyPress();
  for (int i = 0; i < 10; ++i) CHECK(!kb.poll(k));
  CHECK_EQ(kb.busErrors(), 4u);  // 1 + 3 attempts, then it stops
}

TEST(keyboard_pipeline_end_to_end) {
  m9test::FakeKeyboardChip chip(hw::kKeyboardAddressV1);
  hw::I2cKeyboard kb(chip);
  CHECK(kb.begin());
  KeyProcessor kp;
  RingQueue<RawKey, 8> queue;
  RawKey r;
  for (char c : std::string("Hey")) {
    chip.key = static_cast<std::uint8_t>(c);
    kb.notifyKeyPress();
    while (kb.poll(r)) queue.push(r);
  }
  std::string typed;
  while (queue.pop(r)) {
    if (auto e = kp.process(r)) typed += e->ch;
  }
  CHECK_EQ(typed, std::string("Hey"));
}
