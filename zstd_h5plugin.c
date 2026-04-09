#include <zstd.h>
#include "zstd_h5plugin.h"

#define ZSTD_FILTER 32015

DLL_EXPORT size_t zstd_filter(unsigned int flags, size_t cd_nelmts,
	const unsigned int cd_values[], size_t nbytes,
	size_t *buf_size, void **buf)
{
	size_t new_size = 0;
	void *outbuf = NULL;

	if (flags & H5Z_FLAG_REVERSE)
	{
		unsigned long long frame_size = ZSTD_getFrameContentSize(*buf, nbytes);
		if (frame_size == ZSTD_CONTENTSIZE_UNKNOWN)
			goto error;
		if (frame_size == ZSTD_CONTENTSIZE_ERROR)
			goto error;
		if (frame_size > (size_t)-1)
			goto error;

		new_size = (size_t)frame_size;
		outbuf = H5allocate_memory(new_size, 0);
		if (!outbuf)
			goto error;

		new_size = ZSTD_decompress(outbuf, new_size, *buf, nbytes);
		if (ZSTD_isError(new_size))
			goto error;
	}
	else
	{
		int comp_level = (cd_nelmts > 0)? (int)cd_values[0] : ZSTD_CLEVEL_DEFAULT;

		if (comp_level < ZSTD_minCLevel())
			comp_level = ZSTD_minCLevel();
		else if (comp_level > ZSTD_maxCLevel())
			comp_level = ZSTD_maxCLevel();

		new_size = ZSTD_compressBound(nbytes);
		outbuf = H5allocate_memory(new_size, 0);
		if (!outbuf)
			goto error;

		new_size = ZSTD_compress(outbuf, new_size, *buf, nbytes, comp_level);
		if (ZSTD_isError(new_size))
			goto error;
	}

	H5free_memory(*buf);
	*buf = outbuf;
	*buf_size = new_size;
	return new_size;

error:
	if (outbuf)
		H5free_memory(outbuf);
	return 0;
}

DLL_EXPORT H5PL_type_t H5PLget_plugin_type(void)
{
	return H5PL_TYPE_FILTER;
}

DLL_EXPORT const void* H5PLget_plugin_info(void)
{
	static const H5Z_class_t zstd_H5Filter =
	{
		H5Z_CLASS_T_VERS,
		(H5Z_filter_t)(ZSTD_FILTER),
		1, 1,
		"Zstandard compression: http://www.zstd.net",
		NULL, NULL,
		(H5Z_func_t)(zstd_filter)
	};
	return &zstd_H5Filter;
}
