#include "gvltest.h"

#include <ruby/thread.h>
#include <time.h>
#include <errno.h>

static VALUE rb_mGVLTest;

static struct timespec ns_to_timespec(VALUE nsv) {
    unsigned long long int ns = NUM2ULL(nsv);
    struct timespec ts = { ns / 1000000000ULL, ns % 1000000000ULL };
    return ts;
}

static struct timespec seconds_to_timespec(VALUE timev) {
    double time = NUM2DBL(timev);
    unsigned long long int ns = time * 1E9;
    struct timespec ts = { ns / 1000000000ULL, ns % 1000000000ULL };
    return ts;
}

static void durable_sleep(struct timespec ts) {
    int res;
    do {
        res = nanosleep(&ts, &ts);
    } while (res && errno == EINTR);
}

static void busy_wait_ns(unsigned long long int ns) {
    struct timespec start, now;
    clock_gettime(CLOCK_MONOTONIC, &start);
    unsigned long long int start_ns = start.tv_sec * 1000000000ULL + start.tv_nsec;
    unsigned long long int target_ns = start_ns + ns;
    do {
        clock_gettime(CLOCK_MONOTONIC, &now);
    } while ((now.tv_sec * 1000000000ULL + now.tv_nsec) < target_ns);
}

static VALUE sleep_holding_gvl(VALUE self, VALUE timev) {
    durable_sleep(seconds_to_timespec(timev));
    return timev;
}

static void *sleep_without_gvl_i(void *tsv) {
    struct timespec *ts = tsv;
    durable_sleep(*ts);
    return NULL;
}

static VALUE sleep_without_gvl(VALUE self, VALUE timev) {
    struct timespec ts = seconds_to_timespec(timev);
    rb_thread_call_without_gvl(sleep_without_gvl_i, &ts, NULL, NULL);
    return Qnil;
}

static VALUE nanosleep_holding_gvl(VALUE self, VALUE nsv) {
    durable_sleep(ns_to_timespec(nsv));
    return nsv;
}

static VALUE nanosleep_without_gvl(VALUE self, VALUE nsv) {
    struct timespec ts = ns_to_timespec(nsv);
    rb_thread_call_without_gvl(sleep_without_gvl_i, &ts, NULL, NULL);
    return nsv;
}

static VALUE busy_holding_gvl(VALUE self, VALUE nsv) {
    busy_wait_ns(NUM2ULL(nsv));
    return nsv;
}

static void *busy_without_gvl_i(void *ns) {
    busy_wait_ns((unsigned long long int)ns);
    return NULL;
}

static VALUE busy_without_gvl(VALUE self, VALUE nsv) {
    unsigned long long int ns = NUM2ULL(nsv);
    rb_thread_call_without_gvl(busy_without_gvl_i, (void *)ns, NULL, NULL);
    return nsv;
}

static void *nop(void *unused) {
    return NULL;
}

static VALUE nogvl_nop(VALUE self) {
    rb_thread_call_without_gvl(nop, NULL, NULL, NULL);
    return Qnil;
}

RUBY_FUNC_EXPORTED void
Init_gvltest(void)
{
  rb_mGVLTest = rb_define_module("GVLTest");
  rb_define_singleton_method(rb_mGVLTest, "sleep_holding_gvl", sleep_holding_gvl, 1);
  rb_define_singleton_method(rb_mGVLTest, "sleep_without_gvl", sleep_without_gvl, 1);
  rb_define_singleton_method(rb_mGVLTest, "nanosleep_holding_gvl", nanosleep_holding_gvl, 1);
  rb_define_singleton_method(rb_mGVLTest, "nanosleep_without_gvl", nanosleep_without_gvl, 1);
  rb_define_singleton_method(rb_mGVLTest, "busy_holding_gvl", busy_holding_gvl, 1);
  rb_define_singleton_method(rb_mGVLTest, "busy_without_gvl", busy_without_gvl, 1);
  rb_define_singleton_method(rb_mGVLTest, "nogvl_nop", nogvl_nop, 0);
}
