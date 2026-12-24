#include "comm.h"

#define INBOX_SIZE 2048
#define OUTBOX_SIZE 64
#define REPLY_TIMEOUT_MS (60 * 1000)

#define HOURS_MAX (FORECAST_ROWS * FORECAST_ROW_BYTES)
#define LABELS_MAX 768 /* 16 lines of 27 + 1 + 13 + 1, and the NUL */

/* Change the version, and so every key, when the saved layout changes. */
#define SAVE_VERSION 2
#define KEY_HEADER (SAVE_VERSION * 100)
#define KEY_HOURS (KEY_HEADER + 10)
#define KEY_LABELS (KEY_HEADER + 20)
#define KEY_CLOUD_GRAY 1 /* a setting, outside the versioned forecast */
/* Version 1's keys, freed because storage is only 4 KB. */
#define OLD_KEY_FIRST 100
#define OLD_KEY_LAST 129

typedef struct {
	int32_t start;
	int32_t observed;
	int32_t received;
	int32_t config; /* the phone's fingerprint of its settings */
	uint16_t hours_len;
	uint16_t labels_len; /* including the NUL */
	uint8_t flags;
	char condition[sizeof(((Forecast *)0)->condition)];
} Header;

static Forecast *s_forecast;
static CommHandler s_changed;
static CommState s_state;
static AppTimer *s_timer;
static int32_t s_config;
static bool s_wanted; /* a forecast was asked for and has not arrived */
/* The last message's arrays, as they are saved. */
static uint8_t s_hours[HOURS_MAX];
static char s_labels[LABELS_MAX];

/* Values over PERSIST_DATA_MAX_LENGTH go in consecutive keys. */
static bool write_split(uint32_t key, const void *data, size_t len)
{
	const uint8_t *p = data;

	while (len) {
		const size_t n = len < PERSIST_DATA_MAX_LENGTH ?
					 len :
					 PERSIST_DATA_MAX_LENGTH;

		if (persist_write_data(key++, p, n) != (int)n) {
			return false;
		}
		p += n;
		len -= n;
	}
	return true;
}

static bool read_split(uint32_t key, void *data, size_t len)
{
	uint8_t *p = data;

	while (len) {
		const size_t n = len < PERSIST_DATA_MAX_LENGTH ?
					 len :
					 PERSIST_DATA_MAX_LENGTH;

		if (persist_read_data(key++, p, n) != (int)n) {
			return false;
		}
		p += n;
		len -= n;
	}
	return true;
}

/* The header goes last, so that a partial save is never restored. */
static void save(const Header *header)
{
	persist_delete(KEY_HEADER);
	if (!write_split(KEY_HOURS, s_hours, header->hours_len) ||
	    !write_split(KEY_LABELS, s_labels, header->labels_len) ||
	    persist_write_data(KEY_HEADER, header, sizeof(*header)) !=
		    (int)sizeof(*header)) {
		APP_LOG(APP_LOG_LEVEL_WARNING, "forecast not saved");
	}
}

/* Put a header and the arrays into the forecast. */
static bool apply(const Header *header)
{
	if (!forecast_decode_rows(s_forecast, s_hours, header->hours_len)) {
		return false;
	}
	forecast_decode_labels(s_forecast, s_labels);
	s_forecast->start = header->start;
	s_forecast->observed = header->observed;
	s_forecast->received = header->received;
	s_forecast->flags = header->flags;
	snprintf(s_forecast->condition, sizeof(s_forecast->condition), "%s",
		 header->condition);
	s_config = header->config;
	return true;
}

static void restore(void)
{
	Header header;

	for (uint32_t key = OLD_KEY_FIRST; key <= OLD_KEY_LAST; key++) {
		persist_delete(key);
	}
	if (persist_get_size(KEY_HEADER) != (int)sizeof(header) ||
	    persist_read_data(KEY_HEADER, &header, sizeof(header)) !=
		    (int)sizeof(header)) {
		return;
	}
	if (header.hours_len > sizeof(s_hours) || header.labels_len == 0 ||
	    header.labels_len > sizeof(s_labels) ||
	    !read_split(KEY_HOURS, s_hours, header.hours_len) ||
	    !read_split(KEY_LABELS, s_labels, header.labels_len)) {
		return;
	}
	s_labels[header.labels_len - 1] = '\0';
	header.condition[sizeof(header.condition) - 1] = '\0';
	apply(&header);
}

static void cancel_timer(void)
{
	if (s_timer) {
		app_timer_cancel(s_timer);
		s_timer = NULL;
	}
}

static void set_state(CommState state)
{
	s_state = state;
	s_changed();
}

static void timed_out(void *context)
{
	s_timer = NULL;
	set_state(COMM_NO_PHONE);
}

static void wait_for_reply(void)
{
	cancel_timer();
	s_timer = app_timer_register(REPLY_TIMEOUT_MS, timed_out, NULL);
	s_state = COMM_WAITING;
}

/* A number of any width, if the tuple holds one. */
static bool read_int(DictionaryIterator *iter, uint32_t key, int32_t *out)
{
	const Tuple *t = dict_find(iter, key);

	if (!t || (t->type != TUPLE_INT && t->type != TUPLE_UINT)) {
		return false;
	}
	switch (t->length) {
	case 1:
		*out = t->type == TUPLE_INT ? t->value->int8 : t->value->uint8;
		return true;
	case 2:
		*out = t->type == TUPLE_INT ? t->value->int16 :
					      t->value->uint16;
		return true;
	case 4:
		*out = t->value->int32;
		return true;
	default:
		return false;
	}
}

/* A terminated string, or NULL. */
static const char *read_string(DictionaryIterator *iter, uint32_t key)
{
	const Tuple *t = dict_find(iter, key);

	if (!t || t->type != TUPLE_CSTRING || t->length == 0 ||
	    !memchr(t->value->data, '\0', t->length)) {
		return NULL;
	}
	return t->value->cstring;
}

/* Take the forecast from a message. False, with nothing changed, if bad. */
static bool receive_forecast(DictionaryIterator *iter)
{
	const Tuple *hours = dict_find(iter, MESSAGE_KEY_Hours);
	const char *condition = read_string(iter, MESSAGE_KEY_Condition);
	const char *labels = read_string(iter, MESSAGE_KEY_Labels);
	int32_t start, observed, flags, config;
	Header header;

	if (!read_int(iter, MESSAGE_KEY_StartTime, &start) ||
	    !read_int(iter, MESSAGE_KEY_ObsTime, &observed) ||
	    !read_int(iter, MESSAGE_KEY_Flags, &flags) ||
	    !read_int(iter, MESSAGE_KEY_Config, &config) || !condition ||
	    !labels || !hours || hours->type != TUPLE_BYTE_ARRAY ||
	    hours->length == 0 || hours->length > sizeof(s_hours) ||
	    hours->length % FORECAST_ROW_BYTES != 0) {
		return false;
	}

	/* Zeroed first, so that no stray bytes are saved. */
	memset(&header, 0, sizeof(header));
	header.start = start;
	header.observed = observed;
	header.received = time(NULL);
	header.flags = flags;
	header.config = config;
	header.hours_len = hours->length;
	snprintf(header.condition, sizeof(header.condition), "%s", condition);
	snprintf(s_labels, sizeof(s_labels), "%s", labels);
	header.labels_len = strlen(s_labels) + 1;
	memcpy(s_hours, hours->value->data, hours->length);

	if (!apply(&header)) {
		return false;
	}
	save(&header);
	return true;
}

/* The phone's code has started: ask for a forecast only if one is needed. */
static void phone_ready(int32_t config)
{
	if (s_wanted || config != s_config ||
	    !forecast_is_fresh(s_forecast, time(NULL))) {
		comm_refresh();
		return;
	}
	cancel_timer();
	set_state(COMM_OK);
}

static void inbox_received(DictionaryIterator *iter, void *context)
{
	int32_t status, gray, ready, config;

	if (read_int(iter, MESSAGE_KEY_CloudGray, &gray) &&
	    (gray != 0) != comm_cloud_gray()) {
		persist_write_bool(KEY_CLOUD_GRAY, gray != 0);
		s_changed();
	}
	if (read_int(iter, MESSAGE_KEY_Ready, &ready) &&
	    read_int(iter, MESSAGE_KEY_Config, &config)) {
		phone_ready(config);
		return;
	}
	if (!read_int(iter, MESSAGE_KEY_Status, &status)) {
		return;
	}
	cancel_timer();
	s_wanted = false;
	if (status == COMM_OK) {
		set_state(receive_forecast(iter) ? COMM_OK : COMM_NO_DATA);
		return;
	}
	switch (status) {
	case COMM_NETWORK:
	case COMM_NOT_FOUND:
	case COMM_NO_LOCATION:
	case COMM_OUTSIDE:
		set_state(status);
		break;
	default:
		set_state(COMM_NO_DATA);
	}
}

static void inbox_dropped(AppMessageResult reason, void *context)
{
	APP_LOG(APP_LOG_LEVEL_WARNING, "message dropped: %d", reason);
}

static void outbox_failed(DictionaryIterator *iter, AppMessageResult reason,
			  void *context)
{
	cancel_timer();
	set_state(COMM_NO_PHONE);
}

void comm_refresh(void)
{
	DictionaryIterator *iter;

	s_wanted = true;
	if (!connection_service_peek_pebble_app_connection() ||
	    app_message_outbox_begin(&iter) != APP_MSG_OK) {
		cancel_timer();
		set_state(COMM_NO_PHONE);
		return;
	}
	dict_write_uint8(iter, MESSAGE_KEY_Request, 1);
	wait_for_reply();
	app_message_outbox_send();
	s_changed();
}

bool comm_cloud_gray(void)
{
	return persist_read_bool(KEY_CLOUD_GRAY);
}

CommState comm_state(void)
{
	return s_state;
}

void comm_init(Forecast *f, CommHandler changed)
{
	s_forecast = f;
	s_changed = changed;
	restore();
	/*
	 * A recent forecast is shown as it is. Otherwise wait for the phone to
	 * say it is ready, and ask then.
	 */
	if (!forecast_is_fresh(s_forecast, time(NULL))) {
		wait_for_reply();
	}

	app_message_register_inbox_received(inbox_received);
	app_message_register_inbox_dropped(inbox_dropped);
	app_message_register_outbox_failed(outbox_failed);
	app_message_open(INBOX_SIZE, OUTBOX_SIZE);
}

void comm_deinit(void)
{
	cancel_timer();
	app_message_deregister_callbacks();
}
