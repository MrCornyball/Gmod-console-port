#!/usr/bin/env python3
"""Apply narrowly scoped PS4 ABI fixes to the pinned Source SDK checkout."""
from pathlib import Path

header = Path(__import__("os").environ["RUNNER_TEMP"]) / "sourcesdk-minimal/public/tier0/threadtools.h"
source = header.read_text()
start = source.index("template <typename T>\nclass CInterlockedIntT")
end = source.index("\ntypedef CInterlockedIntT<int>", start)
old = source[start:end]
new = r'''template <typename T>
class CInterlockedIntT
{
public:
#if defined(PLATFORM_PS4)
    CInterlockedIntT() : m_value(0) {}
    CInterlockedIntT(T value) : m_value(value) {}
    T GetRaw() const { return __atomic_load_n(&m_value, __ATOMIC_SEQ_CST); }
    operator T() const { return GetRaw(); }
    bool operator!() const { return GetRaw() == 0; }
    bool operator==(T rhs) const { return GetRaw() == rhs; }
    bool operator!=(T rhs) const { return GetRaw() != rhs; }
    T operator++() { return __atomic_add_fetch(&m_value, (T)1, __ATOMIC_SEQ_CST); }
    T operator++(int) { return __atomic_fetch_add(&m_value, (T)1, __ATOMIC_SEQ_CST); }
    T operator--() { return __atomic_sub_fetch(&m_value, (T)1, __ATOMIC_SEQ_CST); }
    T operator--(int) { return __atomic_fetch_sub(&m_value, (T)1, __ATOMIC_SEQ_CST); }
    bool AssignIf(T expected, T desired) {
        return __atomic_compare_exchange_n(&m_value, &expected, desired, false,
                                            __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    }
    T operator=(T value) { return __atomic_exchange_n(&m_value, value, __ATOMIC_SEQ_CST); }
    void operator+=(T value) { __atomic_fetch_add(&m_value, value, __ATOMIC_SEQ_CST); }
    void operator-=(T value) { __atomic_fetch_sub(&m_value, value, __ATOMIC_SEQ_CST); }
    void operator*=(T value) {
        T expected = GetRaw();
        while (!__atomic_compare_exchange_n(&m_value, &expected, (T)(expected * value), false,
                                             __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {}
    }
    void operator/=(T value) {
        T expected = GetRaw();
        for (;;) {
            T desired = (T)(expected / value);
            if (__atomic_compare_exchange_n(&m_value, &expected, desired, false,
                                             __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) break;
        }
    }
    T operator+(T rhs) const { return GetRaw() + rhs; }
    T operator-(T rhs) const { return GetRaw() - rhs; }
#else
    CInterlockedIntT() : m_value(0) { COMPILE_TIME_ASSERT(sizeof(T) == sizeof(long)); }
    CInterlockedIntT(T value) : m_value(value) {}
    T GetRaw() const { return m_value; }
    operator T() const { return m_value; }
    bool operator!() const { return m_value == 0; }
    bool operator==(T rhs) const { return m_value == rhs; }
    bool operator!=(T rhs) const { return m_value != rhs; }
    T operator++() { return (T)ThreadInterlockedIncrement((long *)&m_value); }
    T operator++(int) { return operator++() - 1; }
    T operator--() { return (T)ThreadInterlockedDecrement((long *)&m_value); }
    T operator--(int) { return operator--() + 1; }
    bool AssignIf(T c, T n) { return ThreadInterlockedAssignIf((long *)&m_value, (long)n, (long)c); }
    T operator=(T n) { ThreadInterlockedExchange((long *)&m_value, n); return m_value; }
    void operator+=(T n) { ThreadInterlockedExchangeAdd((long *)&m_value, (long)n); }
    void operator-=(T n) { operator+=(-n); }
    void operator*=(T n) { T o, r; do { o=m_value; r=o*n; } while (!AssignIf(o,r)); }
    void operator/=(T n) { T o, r; do { o=m_value; r=o/n; } while (!AssignIf(o,r)); }
    T operator+(T rhs) const { return m_value + rhs; }
    T operator-(T rhs) const { return m_value - rhs; }
#endif
private:
    volatile T m_value;
};
'''
if old == new:
    print("PS4 interlocked integer compatibility patch already applied")
elif "PLATFORM_PS4" in old:
    raise SystemExit("threadtools.h contains an unexpected partial PS4 patch")
else:
    header.write_text(source[:start] + new + source[end:])
    print("Applied PS4-width-safe interlocked integer implementation")

bitbuf = Path(__import__("os").environ["RUNNER_TEMP"]) / "sourcesdk-minimal/public/tier1/bitbuf.h"
bitbuf_source = bitbuf.read_text()
old_float_bits = """\tlong intVal;\n\n\tstatic_assert(sizeof(long) == sizeof(float));\n\tstatic_assert(sizeof(float) == 4);\n\n\tintVal = *((long*)&val);\n\tWriteUBitLong( intVal, 32 );"""
new_float_bits = """\tint intVal;\n\n\tstatic_assert(sizeof(int) == sizeof(float));\n\tstatic_assert(sizeof(float) == 4);\n\n\tintVal = *((int*)&val);\n\tWriteUBitLong( intVal, 32 );"""
if old_float_bits in bitbuf_source:
    bitbuf.write_text(bitbuf_source.replace(old_float_bits, new_float_bits, 1))
    print("Patched bitbuf float serialization to use 32-bit int on PS4")
elif new_float_bits in bitbuf_source:
    print("PS4 bitbuf float serialization patch already applied")
else:
    raise SystemExit("Could not locate expected bf_write::WriteBitFloat ABI assumption")

crc = Path(__import__("os").environ["RUNNER_TEMP"]) / "sourcesdk-minimal/tier1/checksum_crc.cpp"
crc_source = crc.read_text()
old_alignment = "nFront = ((unsigned int)pb) & 3;"
new_alignment = "nFront = ((uintptr_t)pb) & 3;"
if old_alignment in crc_source:
    crc_source = crc_source.replace(old_alignment, new_alignment, 1)
    if "#include <stdint.h>" not in crc_source and "#include <cstdint>" not in crc_source:
        crc_source = "#include <stdint.h>\\n" + crc_source
    crc.write_text(crc_source)
    print("Patched CRC pointer alignment calculation for 64-bit PS4")
elif new_alignment in crc_source:
    print("PS4 CRC pointer alignment patch already applied")
else:
    raise SystemExit("Could not locate expected checksum_crc pointer truncation")
