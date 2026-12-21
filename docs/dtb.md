# Device Tree Blob (DTB)

The DTB is a binary representation of the device tree and stores integer fields in big-endian byte order. PnutOS parses the DTB to discover hardware during boot.

## DTB Layout

```text
Index   +-------- Header --------+
  0     | magic                  |
        | ...                    |
  2     | off_dt_struct          |---+
  3     | off_dt_strings         |---|---+
        | ...                    |   |   |
  9     | size_dt_struct         |   |   |
        +------------------------+   |   |
        | ...                    |   |   |
        +------------------------+ <-+   |
        |                        |       |
        |    Structure Block     |       |
        |                        |       |
        +------------------------+       |
        | ...                    |       |
        +------------------------+ <-----+
        |                        |
        |     Strings Block      |
        |                        |
        +------------------------+
```

## Header

Each header field is 4 bytes.

- `magic` - magic number (`0xD00DFEED`) used to identify the DTB
- `off_dt_struct` - byte offset of the structure block from the start of the DTB
- `off_dt_strings` - byte offset of the strings block from the start of the DTB
- `size_dt_struct` - size of the structure block in bytes

## Structure Block

The structure block stores the device tree as a linear sequence of tokens and data.

### FDT_BEGIN_NODE

```text
+------------------------+
| FDT_BEGIN_NODE (0x01)  |  4 bytes
+------------------------+
| Node Name              |  Variable length
| (null-terminated)      |
+------------------------+
| Padding                |  0–3 bytes
+------------------------+  4-byte aligned
```

### FDT_END_NODE

```text
+------------------------+
| FDT_END_NODE (0x02)    |  4 bytes
+------------------------+
```

### FDT_PROP

```text
+------------------------+
| FDT_PROP (0x03)        |  4 bytes
+------------------------+
| len                    |  4 bytes
+------------------------+
| nameoff                |  4 bytes
+------------------------+
| Property Value         |  len bytes
+------------------------+
| Padding                |  0–3 bytes
+------------------------+  4-byte aligned
```

- `len` - length of the property value in bytes
- `nameoff` - byte offset of the property name from the start of the strings block

### FDT_NOP

```text
+------------------------+
| FDT_NOP (0x04)         |  4 bytes
+------------------------+
```

### FDT_END

```text
+------------------------+
| FDT_END (0x09)         |  4 bytes
+------------------------+
```

## Strings Block

The strings block stores property names as null-terminated strings. Each name can be accessed using `nameoff`.

## Properties

| Property | Description |
| --- | --- |
| `#address-cells` | Number of 32-bit cells used to represent an address in a child node's `reg` property |
| `#size-cells` | Number of 32-bit cells used to represent a size in a child node's `reg` property |
| `device_type` | String identifying the device type |
| `compatible` | List of strings identifying what the device is compatible with |
| `reg` | Address and size pairs describing the device's address ranges |
| `timebase-frequency` | Timer timebase frequency in Hz |

## Hardware Discovery

| Hardware | Identification |
| --- | --- |
| RAM | `device_type` is `memory` |
| UART | `compatible` contains `ns16550a` |
| PLIC | `compatible` contains `sifive,plic-1.0.0` or `riscv,plic0` |
| Finisher | `compatible` contains `sifive,test1` or `sifive,test0` |

| Information | Source |
| --- | --- |
| Base address and size | First address and size pair in the device's `reg` property, read using the parent node's `#address-cells` and `#size-cells` properties |
| Timer timebase frequency | `timebase-frequency` property of the `cpus` node |

## Design

The DTB serves as the single source of truth for physical device addresses. Therefore, DTB parsing takes place before UART initialization.

If DTB parsing fails, the CPU is halted without printing an error message. This is an intentional design decision to keep the DTB parser independent of the UART driver.

## Software Interface

```c
struct dtb_region {
  uint64_t base;
  uint64_t size;
};

struct dtb_info {
  struct dtb_region memory;
  struct dtb_region uart;
  struct dtb_region plic;
  struct dtb_region finisher;
  uint32_t timebase_frequency;
};

struct dtb_info dtb_parse(const void *dtb);
```

- `struct dtb_region` - stores the physical base address and size of a region
- `struct dtb_info` - stores hardware information extracted from the DTB
- `dtb_parse()` - parses the DTB and returns the extracted hardware information
