#include "test.h"

static void
verify_iso9660_mtime(const char *name, const unsigned char *identifier,
    size_t id_len, int64_t mtime, int expect_zero)
{
	static const unsigned char zero_time[7] = {0};
	struct archive *a;
	struct archive_entry *entry;
	unsigned char *buff;
	size_t buffsize = 1024 * 1024;
	size_t i;
	size_t used = 0;
	int found = 0;

	buff = malloc(buffsize);
	if (!assert(buff != NULL))
		return;

	assert((a = archive_write_new()) != NULL);
	assertEqualIntA(a, ARCHIVE_OK, archive_write_set_format_iso9660(a));
	assertEqualIntA(a, ARCHIVE_OK, archive_write_add_filter_none(a));
	assertEqualIntA(a, ARCHIVE_OK,
	    archive_write_open_memory(a, buff, buffsize, &used));

	assert((entry = archive_entry_new()) != NULL);
	archive_entry_set_pathname(entry, name);
	archive_entry_set_mode(entry, AE_IFREG | 0644);
	archive_entry_set_size(entry, 0);
	archive_entry_set_mtime(entry, (time_t)mtime, 0);
	assertEqualIntA(a, ARCHIVE_OK, archive_write_header(a, entry));
	archive_entry_free(entry);

	assertEqualIntA(a, ARCHIVE_OK, archive_write_close(a));
	assertEqualInt(ARCHIVE_OK, archive_write_free(a));

	for (i = 33; i + id_len <= used; i++) {
		if (memcmp(buff + i, identifier, id_len) == 0) {
			if (expect_zero) {
				assertEqualMem(zero_time, buff + i - 33 + 18,
				    sizeof(zero_time));
			} else {
				assert(memcmp(zero_time, buff + i - 33 + 18,
				    sizeof(zero_time)) != 0);
			}
			found = 1;
			break;
		}
	}
	assert(found);
	free(buff);
}

DEFINE_TEST(test_write_format_iso9660_out_of_range_time)
{
	static const unsigned char id_max[] = "LEAK.TXT;1";
	static const unsigned char id_pre[] = "PRE1900.TXT;1";
	static const unsigned char id_y1900[] = "Y1900.TXT;1";
	static const unsigned char id_y2155[] = "Y2155.TXT;1";
	static const unsigned char id_y2156[] = "Y2156.TXT;1";
	static const unsigned char id_post[] = "POST2155.TXT;1";
	static const unsigned char id_huge[] = "HUGE.TXT;1";

	if (sizeof(time_t) < sizeof(int64_t)) {
		skipping("time_t cannot represent the out-of-range timestamp");
		return;
	}

	/* Unrepresentable in localtime_r() */
	verify_iso9660_mtime("leak.txt", id_max, sizeof(id_max) - 1,
	    INT64_MAX, 1);
	/* 1899-12-30 UTC (tm_year == -1 in all timezones, before 1900) */
	verify_iso9660_mtime("pre1900.txt", id_pre, sizeof(id_pre) - 1,
	    -2209075200LL, 1);
	/* 1900-01-02 12:00:00 UTC (tm_year == 0 in all timezones, valid) */
	verify_iso9660_mtime("y1900.txt", id_y1900, sizeof(id_y1900) - 1,
	    -2208859200LL, 0);
	/* 2155-12-30 12:00:00 UTC (tm_year == 255 in all timezones, valid) */
	verify_iso9660_mtime("y2155.txt", id_y2155, sizeof(id_y2155) - 1,
	    5869425600LL, 0);
	/* 2156-01-02 12:00:00 UTC (tm_year == 256 in all timezones, overflow) */
	verify_iso9660_mtime("y2156.txt", id_y2156, sizeof(id_y2156) - 1,
	    5869684800LL, 1);
	/* Year 2206 (tm_year == 306, exceeds 1-byte unsigned 0..255 range) */
	verify_iso9660_mtime("post2155.txt", id_post, sizeof(id_post) - 1,
	    7447430400LL, 1);
	/* 2147485547-12-30 23:59:59 UTC (tm_year == INT_MAX in all timezones) */
	verify_iso9660_mtime("huge.txt", id_huge, sizeof(id_huge) - 1,
	    67768036191590399LL, 1);
}
