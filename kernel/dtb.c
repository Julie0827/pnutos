#include "dtb.h"
#include "cpu.h"
#include "string.h"

#include <stddef.h>

#define DTB_MAGIC 0xd00dfeed

#define FDT_BEGIN_NODE 0x00000001
#define FDT_END_NODE 0x00000002
#define FDT_PROP 0x00000003
#define FDT_NOP 0x00000004
#define FDT_END 0x00000009

#define DTB_MAX_TRACKED_DEPTH 16

#define DTB_DEFAULT_ADDRESS_CELLS 2
#define DTB_DEFAULT_SIZE_CELLS 1

struct dtb_node {
  const char *name;

  const char *device_type;
  const char *compatible;
  uint32_t compatible_len;
  const uint8_t *reg;

  uint32_t address_cells;
  uint32_t size_cells;
};

struct dtb_state {
  size_t depth;
  struct dtb_node nodes[DTB_MAX_TRACKED_DEPTH];
};

static uint32_t read_be32(const void *ptr) {
  const uint8_t *bytes = ptr;

  return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) | ((uint32_t)bytes[2] << 8) |
         (uint32_t)bytes[3];
}

static bool dtb_is_valid(const void *dtb) {
  return read_be32(dtb) == DTB_MAGIC;
}

static uint32_t dtb_get_header_field(const void *dtb, size_t index) {
  return read_be32((const uint8_t *)dtb + index * 4);
}

static uint32_t dtb_get_struct_offset(const void *dtb) {
  return dtb_get_header_field(dtb, 2);
}

static const void *dtb_get_struct(const void *dtb) {
  return (const uint8_t *)dtb + dtb_get_struct_offset(dtb);
}

static uint32_t dtb_get_strings_offset(const void *dtb) {
  return dtb_get_header_field(dtb, 3);
}

static const void *dtb_get_strings(const void *dtb) {
  return (const uint8_t *)dtb + dtb_get_strings_offset(dtb);
}

static uint32_t dtb_get_struct_size(const void *dtb) {
  return dtb_get_header_field(dtb, 9);
}

static uint32_t read_token(const uint8_t **ptr) {
  uint32_t token = read_be32(*ptr);

  *ptr += 4;

  return token;
}

static const uint8_t *align4(const uint8_t *ptr) {
  uintptr_t addr = (uintptr_t)ptr;

  return (const uint8_t *)((addr + 3) & ~(uintptr_t)3);
}

static const uint8_t *handle_begin_node(const uint8_t *ptr, struct dtb_state *state) {
  const char *name = (const char *)ptr;

  if (*name) state->depth++;

  if (state->depth < DTB_MAX_TRACKED_DEPTH)
    state->nodes[state->depth] = (struct dtb_node){.name = name,
                                                   .address_cells = DTB_DEFAULT_ADDRESS_CELLS,
                                                   .size_cells = DTB_DEFAULT_SIZE_CELLS};

  while (*ptr++) {
  }

  return align4(ptr);
}

static bool is_memory_node(const struct dtb_node *node) {
  return node->device_type && !strcmp(node->device_type, "memory");
}

static bool has_compatible(const struct dtb_node *node, const char *expected) {
  if (!node->compatible) return false;

  size_t offset = 0;

  while (offset < node->compatible_len) {
    const char *val = node->compatible + offset;

    if (!strcmp(val, expected)) return true;

    offset += strlen(val) + 1;
  }

  return false;
}

static bool is_uart_node(const struct dtb_node *node) {
  return has_compatible(node, "ns16550a");
}

static bool is_plic_node(const struct dtb_node *node) {
  return has_compatible(node, "sifive,plic-1.0.0") || has_compatible(node, "riscv,plic0");
}

static bool is_finisher_node(const struct dtb_node *node) {
  return has_compatible(node, "sifive,test1") || has_compatible(node, "sifive,test0");
}

static uint64_t read_cells(const uint8_t *ptr, uint32_t cells) {
  if (cells > 2) cpu_halt();

  uint64_t val = 0;

  for (uint32_t i = 0; i < cells; i++) {
    val = (val << 32) | read_be32(ptr);
    ptr += 4;
  }

  return val;
}

static void read_region(const struct dtb_node *node, const struct dtb_node *parent,
                        struct dtb_region *region) {
  if (!node->reg) cpu_halt();

  region->base = read_cells(node->reg, parent->address_cells);
  region->size = read_cells(node->reg + parent->address_cells * 4, parent->size_cells);
}

static void handle_end_node(struct dtb_state *state, struct dtb_info *info) {
  if (!state->depth) return;

  if (state->depth >= DTB_MAX_TRACKED_DEPTH) {
    state->depth--;
    return;
  }

  const struct dtb_node *node = &state->nodes[state->depth];
  const struct dtb_node *parent = &state->nodes[state->depth - 1];

  if (is_memory_node(node)) read_region(node, parent, &info->memory);
  else if (is_uart_node(node)) read_region(node, parent, &info->uart);
  else if (is_plic_node(node)) read_region(node, parent, &info->plic);
  else if (is_finisher_node(node)) read_region(node, parent, &info->finisher);

  state->depth--;
}

static const uint8_t *handle_prop(const uint8_t *ptr, const uint8_t *strings,
                                  struct dtb_state *state, struct dtb_info *info) {
  uint32_t len = read_be32(ptr);
  ptr += 4;

  uint32_t nameoff = read_be32(ptr);
  ptr += 4;

  const uint8_t *next = align4(ptr + len);
  const size_t depth = state->depth;

  if (depth >= DTB_MAX_TRACKED_DEPTH) return next;

  const char *name = (const char *)(strings + nameoff);
  struct dtb_node *node = &state->nodes[depth];

  if (!strcmp(name, "#address-cells")) node->address_cells = read_be32(ptr);
  else if (!strcmp(name, "#size-cells")) node->size_cells = read_be32(ptr);
  else if (!strcmp(name, "device_type")) node->device_type = (const char *)ptr;
  else if (!strcmp(name, "compatible")) {
    node->compatible = (const char *)ptr;
    node->compatible_len = len;
  } else if (!strcmp(name, "reg")) node->reg = ptr;
  else if (!strcmp(node->name, "cpus") && !strcmp(name, "timebase-frequency"))
    info->timebase_frequency = read_be32(ptr);

  return next;
}

struct dtb_info dtb_parse(const void *dtb) {
  if (!dtb_is_valid(dtb)) cpu_halt();

  const uint8_t *ptr = dtb_get_struct(dtb);
  const uint8_t *end = ptr + dtb_get_struct_size(dtb);
  const uint8_t *strings = dtb_get_strings(dtb);

  struct dtb_state state = {};
  struct dtb_info info = {};

  while (end - ptr >= 4) {
    switch (read_token(&ptr)) {
      case FDT_BEGIN_NODE:
        ptr = handle_begin_node(ptr, &state);
        break;

      case FDT_END_NODE:
        handle_end_node(&state, &info);
        break;

      case FDT_PROP:
        ptr = handle_prop(ptr, strings, &state, &info);
        break;

      case FDT_NOP:
        break;

      case FDT_END:
        return info;

      default:
        cpu_halt();
    }
  }

  cpu_halt();
}
