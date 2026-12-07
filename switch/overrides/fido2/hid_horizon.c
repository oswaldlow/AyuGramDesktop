/*
 * libfido2 HID backend for the Nintendo Switch: there is no way to reach a
 * USB security key from homebrew, so no device is ever listed or opened.
 * Passkey sign-in reports that no key is present.
 */
#include "fido.h"

int
fido_hid_manifest(fido_dev_info_t *devlist, size_t ilen, size_t *olen)
{
	(void)devlist;
	(void)ilen;
	*olen = 0;
	return FIDO_OK;
}

void *
fido_hid_open(const char *path)
{
	(void)path;
	return NULL;
}

void
fido_hid_close(void *handle)
{
	(void)handle;
}

int
fido_hid_set_sigmask(void *handle, const fido_sigset_t *sigmask)
{
	(void)handle;
	(void)sigmask;
	return FIDO_ERR_INTERNAL;
}

int
fido_hid_read(void *handle, unsigned char *buf, size_t len, int ms)
{
	(void)handle;
	(void)buf;
	(void)len;
	(void)ms;
	return -1;
}

int
fido_hid_write(void *handle, const unsigned char *buf, size_t len)
{
	(void)handle;
	(void)buf;
	(void)len;
	return -1;
}

size_t
fido_hid_report_in_len(void *handle)
{
	(void)handle;
	return 0;
}

size_t
fido_hid_report_out_len(void *handle)
{
	(void)handle;
	return 0;
}
