#pragma once
// Names of the entities that read or write a Modbus register directly. One list
// for every evaluation: registers without response, register observation,
// reference comparison and invalidation on a bus outage. scripts/test.sh
// checks that it matches the modbus_controller entries in therma-v.yaml.
#include <cstring>
#include "esphome/core/entity_base.h"
#include "esphome/core/version.h"

namespace register_list {

// Name of an entity. ESPHome 2026.11 deprecated get_name() and 2027.5 removes
// it; its replacement does not exist in 2026.9 (min_version). The result is
// valid until the next call, main loop only.
inline const char *name_of(const esphome::EntityBase *entity) {
#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 11, 0)
  static char buffer[esphome::ENTITY_NAME_BUF_SIZE];
  return entity->get_name_to(buffer).c_str();
#else
  return entity->get_name().c_str();
#endif
}

inline bool is_register(const char *name) {
  static const char *const NAMES[] = {
      // sensor
      "Outdoor Temperature Unit Sensor",
      "Room Temperature",
      "Water Return Temperature",
      "Water Flow Temperature",
      "Hot Water Temperature",
      "High Pressure",
      "Low Pressure",
      "Suction Gas Temperature",
      "Unit Apparent Power",
      "Inverter Discharge Temperature",
      "Outdoor Heat Exchanger",
      "Outdoor Heat Exchanger (Mirror Register)",
      "Refrigerant Liquid Temperature",
      "IR09 Constant",
      "IR13 Refrigerant Constant",
      "IR10 Unassigned",
      "Compressor Speed",
      "IR27 Unassigned",
      "Operating Mode Raw",
      "HR25 Unassigned",
      "HR27 Unassigned",
      "HR28 Unassigned",
      // binary_sensor
      "Defrost Active",
      "Compressor Ready",
      "Vapor Injection",
      "DI09 Hot Water Mode",
      "CO5 Unassigned (Read Only)",
      "Heating Circuit 1 Inverted",
      "DI32 Unassigned",
      "Heating Circuit 1",
      "Outdoor Unit Running",
      "Backup Heater Level 1",
      "Backup Heater Level 2",
      // number, select, switch
      "Heating Circuit 1 Setpoint",
      "Hot Water Setpoint",
      "Operating Mode",
      "Silent Mode",
      "Hot Water Enable",
  };
  for (const char *n : NAMES)
    if (std::strcmp(n, name) == 0)
      return true;
  return false;
}

}  // namespace register_list
