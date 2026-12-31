// Host-only parser tests. No network, SDK or device required.
#include <assert.h>
#include "../src/wpa_ap.h"

int main(void) {
	wpaApConfig_t ap;
	char line[160], name[34], key[65];
	memset(name, 's', 33);
	memset(key, 'x', 64);
	name[33] = key[64] = 0;
	assert(sizeof(ap) == 102);
	assert(WPAAP_Parse("\"Rennhund Plus\" \"a $CH1 b\" 6", &ap));
	assert(WPAAP_Valid(&ap) && ap.channel == 6);
	assert(!strcmp(ap.ssid, "Rennhund Plus") && !strcmp(ap.key, "a $CH1 b"));
	wpaApConfig_t saved = ap;
	const char *invalid[] = {
		NULL, "", "\"\" abcdefgh", "ssid", "ssid \"\"", "ssid 1234567",
		"ssid \"unterminated", "\"ssid\"bad abcdefgh", "ssid abcdefgh 0",
		"ssid abcdefgh 14", "ssid abcdefgh -1", "ssid abcdefgh 257",
		"ssid abcdefgh 6x", "ssid abcdefgh 6 7", "ssid \"abcd\nefg\"",
		"ssid \"abcd\x7f" "efg\"", "\"off\""
	};
	for (size_t i = 0; i < sizeof(invalid)/sizeof(invalid[0]); ++i) {
		assert(!WPAAP_Parse(invalid[i], &ap));
		assert(!memcmp(&ap, &saved, sizeof(ap)));
	}
	strcpy(line, name);
	strcat(line, " ");
	strcat(line, key);
	assert(!WPAAP_Parse(line, &ap));
	assert(!WPAAP_Parse(line + 1, &ap)); // 64-byte key
	line[strlen(line)-1] = 0;
	assert(!WPAAP_Parse(line, &ap)); // 33-byte SSID
	assert(WPAAP_Parse(line + 1, &ap));
	assert(strlen(ap.ssid) == 32 && strlen(ap.key) == 63 && ap.channel == 1);
	strcat(line, " 13");
	assert(WPAAP_Parse(line + 1, &ap) && ap.channel == 13);
	ap.key[63] = 'x';
	assert(!WPAAP_Valid(&ap));
	assert(WPAAP_Parse("off", &ap) && !WPAAP_Enabled(&ap));
	assert(!ap.key[0] && !ap.ssid[0]);
	return 0;
}
