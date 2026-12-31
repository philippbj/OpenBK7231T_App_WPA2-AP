#ifndef OBK_WPA_AP_H
#define OBK_WPA_AP_H

#include <stdbool.h>
#include <string.h>

// Byte fields only. Stored in the reserved tail of the v4/v5 configuration.
typedef struct {
	char tag[4];
	char ssid[33];
	char key[64];
	unsigned char channel;
} wpaApConfig_t;

static inline bool WPAAP_Enabled(const wpaApConfig_t *ap) {
	return memcmp(ap->tag, "RHA1", 4) == 0;
}

static inline bool WPAAP_Valid(const wpaApConfig_t *ap) {
	if (!WPAAP_Enabled(ap) || !ap->ssid[0] || ap->ssid[32] || ap->key[63]
		|| ap->channel < 1 || ap->channel > 13 || strlen(ap->key) < 8)
		return false;
	for (const unsigned char *p = (const unsigned char *)ap->key; *p; ++p) {
		if (*p < 32 || *p > 126 || *p == '"')
			return false;
	}
	return true;
}

// The script tokenizer can expand variables and accepts unterminated quotes.
// Read literal fields with strict bounds instead. Never truncate credentials.
static inline const char *WPAAP_Field(const char *p, char *out, size_t capacity) {
	while (*p == ' ' || *p == '\t') ++p;
	bool quoted = *p == '"';
	if (quoted) ++p;
	while (*p && *p != '"' && (quoted || (*p != ' ' && *p != '\t'))) {
		if ((unsigned char)*p < 32 || *p == 127 || capacity <= 1)
			return NULL;
		*out++ = *p++;
		--capacity;
	}
	*out = 0;
	if (quoted) {
		if (*p != '"') return NULL;
		++p;
	}
	if (*p && *p != ' ' && *p != '\t') return NULL;
	while (*p == ' ' || *p == '\t') ++p;
	return p;
}

static inline bool WPAAP_Parse(const char *args, wpaApConfig_t *out) {
	wpaApConfig_t ap;
	if (!args || !out) return false;
	memset(&ap, 0, sizeof(ap));
	while (*args == ' ' || *args == '\t') ++args;
	const char *p = WPAAP_Field(args, ap.ssid, sizeof(ap.ssid));
	if (!p) return false;
	if (!*p && strcmp(ap.ssid, "off") == 0 && args[0] != '"') {
		memset(out, 0, sizeof(*out));
		return true;
	}
	p = WPAAP_Field(p, ap.key, sizeof(ap.key));
	if (!p) return false;
	ap.channel = 1;
	if (*p) {
		if (*p < '1' || *p > '9') return false;
		ap.channel = *p++ - '0';
		if (*p >= '0' && *p <= '9')
			ap.channel = ap.channel * 10 + (*p++ - '0');
		while (*p == ' ' || *p == '\t') ++p;
		if (*p) return false;
	}
	memcpy(ap.tag, "RHA1", 4);
	if (!WPAAP_Valid(&ap)) return false;
	*out = ap;
	return true;
}

#endif
