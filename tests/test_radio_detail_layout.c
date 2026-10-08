#include "ui/detail_layout.h"

#include <assert.h>
#include <string.h>

static void check(const char *input, const char *expected)
{
    char output[256];
    const size_t n = radio_detail_layout_line(input, strlen(input), output,
                                               sizeof(output), 14);
    assert(n == strlen(expected));
    assert(strcmp(output, expected) == 0);
}

static unsigned unit_width(uint32_t letter, uint32_t next)
{
    (void)letter;
    (void)next;
    return 1;
}

int main(void)
{
    check("Identity: AA:BB:CC:DD:EE:FF", "Identity      AA:BB:CC:DD:EE:FF");
    check("Protocol: BLE", "Protocol      BLE");
    check("UUID: 0000180D-0000-1000-8000-00805F9B34FB",
          "UUID          0000180D-0000-1000-8000-00805F9B34FB");
    check("IEEE prefix (36-bit): Example Org", "IEEE prefix (36-bit) Example Org");
    check("Address: https://example.test/a:b", "Address       https://example.test/a:b");
    check("https://example.test/a:b", "https://example.test/a:b");
    check("  0x004C 01:02:03", "  0x004C 01:02:03");
    check("Custom: value: with colons", "Custom: value: with colons");
    check("Name:", "Name          ");
    check("OBSERVED", "OBSERVED");
    check("RESOLVED", "RESOLVED");
    check("POSSIBLE", "POSSIBLE");
    check("SEEN", "SEEN");
    check("RAW", "RAW");
    check("", "");
    for (unsigned repeat = 0; repeat < 100; ++repeat)
        check("BSSID: AA:BB:CC:DD:EE:FF", "BSSID         AA:BB:CC:DD:EE:FF");
    char long_value[220], output[32];
    memset(long_value, 'x', sizeof(long_value));
    memcpy(long_value, "Name: ", 6);
    const size_t n = radio_detail_layout_line(long_value, sizeof(long_value),
                                               output, sizeof(output), 14);
    assert(n == sizeof(output) - 1);
    assert(output[31] == '\0');
    char complete[256];
    const size_t complete_length = radio_detail_layout_line(long_value, sizeof(long_value),
                                                            complete, sizeof(complete), 14);
    assert(complete_length == 14 + sizeof(long_value) - 6);
    assert(memcmp(complete + 14, long_value + 6, sizeof(long_value) - 6) == 0);
    assert(radio_detail_layout_line(NULL, 0, output, sizeof(output), 14) == 0);
    assert(output[0] == '\0');
    char wrapped[256];
    const char *mac = "Address: AA:BB:CC:DD:EE:FF";
    radio_detail_layout_line_width(mac, strlen(mac), wrapped, sizeof(wrapped), 10, 15, unit_width);
    assert(strcmp(wrapped, "Address   AA:BB\n  :CC:DD:EE:FF") == 0);
    const char *utf8 = "Name: éééééé";
    radio_detail_layout_line_width(utf8, strlen(utf8), wrapped, sizeof(wrapped), 6, 8, unit_width);
    assert(strcmp(wrapped, "Name  éé\n  éééé") == 0);
    memset(wrapped, 'x', sizeof(wrapped));
    assert(radio_detail_layout_line_width(utf8, strlen(utf8), wrapped, 8, 6, 8, unit_width) == 6);
    assert(wrapped[6] == '\0');
    size_t label = 0, value = 0;
    assert(!radio_detail_layout_field("Services:", 9, &label, &value));
    assert(!radio_detail_layout_field("SEEN · 3 observations", 21, &label, &value));
    return 0;
}
