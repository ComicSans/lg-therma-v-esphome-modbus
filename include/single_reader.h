#pragma once
// One-shot read of an arbitrary register, for the scan buttons in
// therma-v.yaml. Replaces ModbusCommandItem::create_read_command, which ESPHome
// 2026.9 deprecated and 2027.3 removes (issue #1).
//
// This is the route ESPHome itself recommends: a subclass of
// ModbusClientDevice on the same hub and device address as the
// modbus_controller. Requests therefore go through the same queue as normal
// polling. If a register answers with an exception (it does not exist) or not
// at all, no callback follows; outstanding() tells when all requests are done.
#include <cstring>
#include <functional>
#include <span>
#include <string>
#include <utility>
#include <vector>
#include "esphome/components/modbus/modbus.h"
#include "esphome/core/helpers.h"

namespace single_reader {

using esphome::modbus::EntityType;

class SingleReader : public esphome::modbus::ModbusClientDevice {
 public:
  // Callback with register type, address and value (coils and discrete inputs: 0/1).
  using Callback = std::function<void(EntityType kind, uint16_t address, uint16_t value)>;

  SingleReader(esphome::modbus::ModbusClientHub *hub, uint8_t device_address, Callback callback)
      : ModbusClientDevice(hub, device_address), callback_(std::move(callback)) {}

  // Queues a single read. false = refused by the hub; no callback follows.
  bool read_one(EntityType kind, uint16_t address) {
    if (!this->read_entities(kind, address, 1))
      return false;
    this->outstanding_++;
    return true;
  }

  // Accepted requests that are neither answered nor given up yet.
  int outstanding() const { return this->outstanding_; }

  // Prefix as used in the register map: IR, HR, DI, CO.
  static const char *prefix(EntityType kind) {
    switch (kind) {
      case EntityType::INPUT_REGISTER:
        return "IR";
      case EntityType::HOLDING:
        return "HR";
      case EntityType::DISCRETE_INPUT:
        return "DI";
      case EntityType::COIL:
        return "CO";
      default:
        return "??";
    }
  }

 protected:
  // The hub ends every accepted request with exactly one of these four.
  void on_response(std::span<const uint8_t> request, std::span<const uint8_t> response) override {
    this->finish_one_();
    ModbusClientDevice::on_response(request, response);
  }
  void on_error(std::span<const uint8_t> request, esphome::modbus::ExceptionCode code) override {
    this->finish_one_();
    ModbusClientDevice::on_error(request, code);
  }
  void on_not_sent(std::span<const uint8_t> request) override { this->finish_one_(); }
  bool on_no_response(std::span<const uint8_t> request) override {
    this->finish_one_();
    return false;  // no retry
  }

  void on_read_registers(EntityType kind, uint16_t address, std::span<const uint16_t> values,
                         esphome::modbus::ResponseStatus status) override {
    if (!esphome::modbus::succeeded(status) || values.empty())
      return;
    this->callback_(kind, address, values[0]);
  }
  void on_read_bits(EntityType kind, uint16_t address, esphome::modbus::PackedBits bits,
                    esphome::modbus::ResponseStatus status) override {
    if (!esphome::modbus::succeeded(status) || bits.size() == 0)
      return;
    this->callback_(kind, address, bits[0] ? 1 : 0);
  }

 private:
  void finish_one_() {
    if (this->outstanding_ > 0)
      this->outstanding_--;
  }

  Callback callback_;
  int outstanding_{0};
};

struct Hit {
  EntityType kind;
  uint16_t address;
  uint16_t value;
};

// State of the two scan buttons, kept here because ESPHome declares its
// globals before the includes.
inline std::vector<Hit> edge_hits;
inline std::vector<Hit> wide_scan_hits;
inline SingleReader *edge_reader = nullptr;

// Hits as text of at most max_len bytes (a Home Assistant state holds 255):
// "IR9=19, IR10=0" if that fits, otherwise the addresses alone as ranges,
// "IR9-27, HR24-29"; the values are in the log then.
inline std::string format_hits(const std::vector<Hit> &hits, size_t max_len) {
  std::string text;
  for (const auto &hit : hits) {
    if (!text.empty())
      text += ", ";
    text += esphome::str_sprintf("%s%u=%u", SingleReader::prefix(hit.kind), hit.address, hit.value);
  }
  if (text.size() <= max_len)
    return text;

  static const char *const NOTE = " (values in the log)";
  static const char *const CUT = ", ...";
  const size_t room = max_len - std::strlen(NOTE) - std::strlen(CUT);
  text.clear();
  for (size_t i = 0; i < hits.size();) {
    size_t end = i;
    while (end + 1 < hits.size() && hits[end + 1].kind == hits[i].kind &&
           hits[end + 1].address == hits[end].address + 1)
      end++;
    std::string part = esphome::str_sprintf("%s%u", SingleReader::prefix(hits[i].kind), hits[i].address);
    if (end > i)
      part += esphome::str_sprintf("-%u", hits[end].address);
    if (text.size() + part.size() + 2 > room) {
      text += CUT;
      break;
    }
    if (!text.empty())
      text += ", ";
    text += part;
    i = end + 1;
  }
  return text + NOTE;
}

}  // namespace single_reader
