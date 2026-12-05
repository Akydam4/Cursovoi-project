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
int add_to_buffer(Event *buffer, int *count, int max_size, Event item);
int print_events(Event *arr, int count);

int main()
{
	setlocale(LC_ALL, "");

	Event buffer[MAX_EVENTS];
	char line[LINE_LEN];
	int buf_count = 0;

	printf("Вводите сообщения (пустая строка - завершить):\n");
	while (read_line(line, LINE_LEN) && line[0] != '\0')
	{
		Event ev;
		if (parse_event(line, &ev))
		{
			if (!add_to_buffer(buffer, &buf_count, MAX_EVENTS, ev))
			{
				printf("Буфер переполнен\n");
				break;
			}
		}
		else
		{
			printf("Ошибка в формате сообщения\n");
		}
	}

	printf("\nСодержимое буфера (%d):\n", buf_count);
	print_events(buffer, buf_count);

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

int add_to_buffer(Event *buffer, int *count, int max_size, Event item)
{
	if (buffer == NULL || count == NULL)
	{
		return 0;
	}

	if (*count < 0 || *count >= max_size)
	{
		return 0;
	}

	buffer[*count] = item;
	(*count)++;

	return 1;
}

int print_events(Event *arr, int count)
{
	if (arr == NULL || count <= 0)
	{
		printf("Список пуст\n");
		return 0;
	}

	printf("N\tВремя\tУзел\tКопии\tСбои\n");
	for (int i = 0; i < count; i++)
	{
		printf("%d\t%02d:%02d\t%02d\t%d\t%d\n",
			i + 1, arr[i].h, arr[i].m, arr[i].node, arr[i].backups, arr[i].failures);
	}

	return count;
}
