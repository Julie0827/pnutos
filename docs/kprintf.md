# kprintf

`kprintf()` provides formatted output for the PnutOS kernel.

## Interface

```c
void kprintf(const char *fmt, ...);
```

- `fmt` - format string
- `...` - arguments corresponding to the format specifiers

```c
void vkprintf(const char *fmt, va_list args);
```

- `fmt` - format string
- `args` - arguments corresponding to the format specifiers, stored in a `va_list`

## Supported Format Specifiers

| Specifier | Description |
|---|---|
| `%c` | Character |
| `%s` | String |
| `%d` | Signed decimal integer |
| `%u` | Unsigned decimal integer |
| `%x` | Unsigned hexadecimal integer |
| `%ld` | Signed long decimal integer |
| `%lu` | Unsigned long decimal integer |
| `%lx` | Unsigned long hexadecimal integer |
| `%p` | Pointer |
| `%%` | Literal `%` |

## Field Width, Alignment, and Padding

`kprintf()` supports minimum field widths, left or right alignment, and zero-padding.

| Syntax | Description |
|---|---|
| `%<width><specifier>` | Set minimum width and right-align |
| `%-<width><specifier>` | Set minimum width and left-align |
| `%0<width><specifier>` | Set minimum width, right-align, and zero-pad |
| `%*<specifier>` | Get minimum width from an argument (pos: right-align, neg: left-align) |
| `%-*<specifier>` | Get minimum width from an argument and left-align |
| `%0*<specifier>` | Get minimum width from an argument (pos: right-align and zero-pad, neg: left-align) |

| Flag | Description |
|---|---|
| `-` | Left-align the output |
| `0` | Zero-pad integers and pointers |

- Flags may appear in any order.
- The `0` flag is ignored for left-aligned output, characters, and strings.

### Examples

```c
kprintf("%10s", "hello");          // "     hello"
kprintf("%-10d", 123);             // "123       "
kprintf("%*x", 10, 0xabcU);        // "       abc"
kprintf("%-*c", 10, 'A');          // "A         "
kprintf("%010d", -123);            // "-000000123"
kprintf("%010x", 0xabcU);          // "0000000abc"
kprintf("%0*u", 10, 123U);         // "0000000123"
kprintf("%018p", (void *)0x1234);  // "0x0000000000001234"
```

## Design

`kprintf()` initializes a `va_list` and delegates formatting to `vkprintf()`.

`vkprintf()` parses the format string and writes output through the UART interface.
