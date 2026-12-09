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
  CHECK(hw::decodeKeyboardByte(0x0D, k) && k.code == raw::kEnter);
  CHECK(hw::decodeKeyboardByte(0xB5, k) && k.code == raw::kUp);
  CHECK(hw::decodeKeyboardByte(0xB7, k) && k.code == raw::kRight);
  CHECK(!hw::decodeKeyboardByte(0xEE, k));
}

TEST(i2c_keyboard_reads_from_bus) {
  m9test::FakeI2cBus bus;
  hw::I2cKeyboard kb(bus);
  bus.bytes = {'h', 'i', 0x0D};
  RawKey k;
  CHECK(kb.poll(k) && k.code == 'h');
  CHECK_EQ(bus.lastAddress, hw::kKeyboardAddressAssumed);
  CHECK(kb.poll(k) && k.code == 'i');
  CHECK(kb.poll(k) && k.code == raw::kEnter);
  CHECK(!kb.poll(k));  // idle returns 0
  bus.fail = true;
  CHECK(!kb.poll(k));
  CHECK_EQ(kb.busErrors(), 1u);
}

TEST(keyboard_pipeline_end_to_end) {
  m9test::FakeI2cBus bus;
  hw::I2cKeyboard kb(bus);
  KeyProcessor kp;
  RingQueue<RawKey, 8> queue;
  bus.bytes = {'h', 'e', 'y'};
  RawKey r;
  while (kb.poll(r)) queue.push(r);
  std::string typed;
  while (queue.pop(r)) {
    if (auto e = kp.process(r)) typed += e->ch;
  }
  CHECK_EQ(typed, std::string("hey"));
}
