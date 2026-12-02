#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <locale.h>

#define MAX_EVENTS 100
#define MAX_ARCHIVE 500
#define ARCHIVE_TIME 120
#define MIN_IN_HOUR 60
#define HOURS_IN_DAY 24
#define MIN_IN_DAY 1440
#define LINE_LEN 256
#define NAME_LEN 128
#define FIELDS_COUNT 5

typedef struct
{
	int h;
	int m;
	int node;
	int backups;
	int failures;
} Event;

int main()
{
	setlocale(LC_ALL, "");

	Event ev;
	ev.h = 8;
	ev.m = 15;
	ev.node = 1;
	ev.backups = 12;
	ev.failures = 0;

	printf("Система резервирования (вариант 40)\n");
	printf("Запись: %02d:%02d %02d %d %d\n", ev.h, ev.m, ev.node, ev.backups, ev.failures);

	return 0;
}
