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

int read_line(char *str, int size);
int parse_event(char *line, Event *ev);

int main()
{
	setlocale(LC_ALL, "");

	char line[LINE_LEN];
	Event ev;

	printf("Введите сообщение (час:минута узел копии сбои): ");
	if (read_line(line, LINE_LEN) && parse_event(line, &ev))
	{
		printf("Время: %02d:%02d, узел: %d, копии: %d, сбои: %d\n",
			ev.h, ev.m, ev.node, ev.backups, ev.failures);
	}
	else
	{
		printf("Ошибка в формате сообщения\n");
	}

	return 0;
}

int read_line(char *str, int size)
{
	if (str == NULL || size <= 1)
	{
		return 0;
	}

	if (fgets(str, size, stdin) == NULL)
	{
		str[0] = '\0';
		return 0;
	}

	int len = (int)strlen(str);
	while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r'))
	{
		str[len - 1] = '\0';
		len--;
	}

	return 1;
}

int parse_event(char *line, Event *ev)
{
	if (line == NULL || ev == NULL)
	{
		return 0;
	}

	int h, m, node, backups, failures;
	char extra;

	int n = sscanf(line, "%d:%d %d %d %d %c", &h, &m, &node, &backups, &failures, &extra);
	if (n != FIELDS_COUNT)
	{
		return 0;
	}

	if (h < 0 || h >= HOURS_IN_DAY || m < 0 || m >= MIN_IN_HOUR)
	{
		return 0;
	}

	if (node <= 0 || backups < 0 || failures < 0)
	{
		return 0;
	}

	ev->h = h;
	ev->m = m;
	ev->node = node;
	ev->backups = backups;
	ev->failures = failures;

	return 1;
}
