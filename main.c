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
int get_time_diff(Event start_ev, Event cur_ev);
int should_archive(Event *buffer, int count, int max_size, int limit_min);
int is_duplicate(Event a, Event b);
int filter_duplicates(Event *src, int src_count, Event *dst, int *removed);
int sort_events(Event *arr, int count);
int find_closest(Event *arr, int count, int target);
int write_archive(char *filename, Event *arr, int count, int append);
int archive_buffer(Event *buffer, int *count, char *filename, int append, int *removed);
int load_from_file(char *in_name, char *arch_name, Event *buffer, int *count,
	int *received, int *before_flt, int *removed, int *archived);
int read_archive(char *filename, Event *arr, int max_size);
int print_events(Event *arr, int count);

int main()
{
	setlocale(LC_ALL, "");

	Event buffer[MAX_EVENTS];
	Event arch_list[MAX_ARCHIVE];
	char line[LINE_LEN];
	char in_file[NAME_LEN] = "input.txt";
	char arch_file[NAME_LEN] = "archive.txt";

	int buf_count = 0;
	int total_received = 0;
	int total_before = 0;
	int total_removed = 0;
	int total_archived = 0;
	int choice = -1;

	printf("Система резервирования (вариант 40)\n");

	while (choice != 0)
	{
		printf("\nМеню:\n");
		printf("1 - Загрузить сообщения из файла\n");
		printf("2 - Ввести сообщение вручную\n");
		printf("3 - Показать оперативный буфер\n");
		printf("4 - Архивировать текущий буфер\n");
		printf("5 - Найти ближайшую запись в архиве\n");
		printf("0 - Выход\n");
		printf("Выберите операцию: ");

		if (!read_line(line, LINE_LEN))
		{
			break;
		}

		if (sscanf(line, "%d", &choice) != 1)
		{
			printf("Некорректный ввод\n");
			choice = -1;
			continue;
		}

		if (choice == 1)
		{
			int read_cnt = load_from_file(in_file, arch_file, buffer, &buf_count,
				&total_received, &total_before, &total_removed, &total_archived);
			if (read_cnt < 0)
			{
				printf("Ошибка открытия файла\n");
			}
			else
			{
				printf("Прочитано: %d, в архиве: %d, в буфере: %d\n",
					read_cnt, total_archived, buf_count);
			}
		}
		else if (choice == 2)
		{
			Event ev;
			printf("Введите сообщение: ");
			if (read_line(line, LINE_LEN) && parse_event(line, &ev))
			{
				if (add_to_buffer(buffer, &buf_count, MAX_EVENTS, ev))
				{
					total_received++;
					if (should_archive(buffer, buf_count, MAX_EVENTS, ARCHIVE_TIME))
					{
						int rem = 0;
						int bef = buf_count;
						int wr = archive_buffer(buffer, &buf_count, arch_file, 1, &rem);
						if (wr >= 0)
						{
							total_before += bef;
							total_removed += rem;
							total_archived += wr;
						}
					}
				}
			}
		}
		else if (choice == 3)
		{
			print_events(buffer, buf_count);
		}
		else if (choice == 4)
		{
			int rem = 0;
			int bef = buf_count;
			int wr = archive_buffer(buffer, &buf_count, arch_file, 1, &rem);
			if (wr > 0)
			{
				total_before += bef;
				total_removed += rem;
				total_archived += wr;
			}
		}
		else if (choice == 5)
		{
			int cnt = read_archive(arch_file, arch_list, MAX_ARCHIVE);
			int target = 0;
			printf("Введите число копий: ");
			if (cnt > 0 && read_line(line, LINE_LEN) && sscanf(line, "%d", &target) == 1)
			{
				int idx = find_closest(arch_list, cnt, target);
				if (idx >= 0)
				{
					print_events(&arch_list[idx], 1);
				}
			}
		}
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

int get_time_diff(Event start_ev, Event cur_ev)
{
	int t1 = start_ev.h * MIN_IN_HOUR + start_ev.m;
	int t2 = cur_ev.h * MIN_IN_HOUR + cur_ev.m;
	int diff = t2 - t1;

	if (diff < 0)
	{
		diff += MIN_IN_DAY;
	}

	return diff;
}

int should_archive(Event *buffer, int count, int max_size, int limit_min)
{
	if (buffer == NULL || count <= 0)
	{
		return 0;
	}

	if (count >= max_size)
	{
		return 1;
	}

	if (count < 2)
	{
		return 0;
	}

	int elapsed = get_time_diff(buffer[0], buffer[count - 1]);
	if (elapsed >= limit_min)
	{
		return 1;
	}

	return 0;
}

int is_duplicate(Event a, Event b)
{
	if (a.node == b.node && a.backups == b.backups)
	{
		return 1;
	}

	return 0;
}

int filter_duplicates(Event *src, int src_count, Event *dst, int *removed)
{
	if (removed != NULL)
	{
		*removed = 0;
	}

	if (src == NULL || dst == NULL || removed == NULL || src_count <= 0)
	{
		return 0;
	}

	int dst_count = 0;
	int rem_cnt = 0;

	for (int i = 0; i < src_count; i++)
	{
		int dup = 0;
		for (int j = 0; j < dst_count; j++)
		{
			if (is_duplicate(dst[j], src[i]))
			{
				dup = 1;
				break;
			}
		}

		if (dup)
		{
			rem_cnt++;
		}
		else
		{
			dst[dst_count] = src[i];
			dst_count++;
		}
	}

	*removed = rem_cnt;
	return dst_count;
}

int sort_events(Event *arr, int count)
{
	if (arr == NULL || count <= 1)
	{
		return 0;
	}

	int swaps = 0;
	for (int i = 0; i < count - 1; i++)
	{
		for (int j = 0; j < count - 1 - i; j++)
		{
			int t1 = arr[j].h * MIN_IN_HOUR + arr[j].m;
			int t2 = arr[j + 1].h * MIN_IN_HOUR + arr[j + 1].m;

			if (t1 > t2)
			{
				Event tmp = arr[j];
				arr[j] = arr[j + 1];
				arr[j + 1] = tmp;
				swaps++;
			}
		}
	}

	return swaps;
}

int find_closest(Event *arr, int count, int target)
{
	if (arr == NULL || count <= 0)
	{
		return -1;
	}

	int best_idx = 0;
	int min_diff = abs(arr[0].backups - target);

	for (int i = 1; i < count; i++)
	{
		int cur_diff = abs(arr[i].backups - target);
		if (cur_diff < min_diff)
		{
			min_diff = cur_diff;
			best_idx = i;
		}
	}

	return best_idx;
}

int write_archive(char *filename, Event *arr, int count, int append)
{
	if (filename == NULL || count < 0 || (arr == NULL && count > 0))
	{
		return -1;
	}

	FILE *fp;
	if (append)
	{
		fp = fopen(filename, "a");
	}
	else
	{
		fp = fopen(filename, "w");
	}

	if (fp == NULL)
	{
		return -1;
	}

	for (int i = 0; i < count; i++)
	{
		fprintf(fp, "%02d:%02d %02d %d %d\n",
			arr[i].h, arr[i].m, arr[i].node, arr[i].backups, arr[i].failures);
	}

	fclose(fp);
	return count;
}

int archive_buffer(Event *buffer, int *count, char *filename, int append, int *removed)
{
	if (buffer == NULL || count == NULL || filename == NULL || removed == NULL)
	{
		return -1;
	}

	if (*count <= 0)
	{
		*removed = 0;
		return 0;
	}

	Event clean_buf[MAX_EVENTS];
	int clean_cnt = filter_duplicates(buffer, *count, clean_buf, removed);
	sort_events(clean_buf, clean_cnt);

	int written = write_archive(filename, clean_buf, clean_cnt, append);
	if (written < 0)
	{
		return -1;
	}

	*count = 0;
	return written;
}

int load_from_file(char *in_name, char *arch_name, Event *buffer, int *count,
	int *received, int *before_flt, int *removed, int *archived)
{
	if (in_name == NULL || arch_name == NULL || buffer == NULL || count == NULL ||
		received == NULL || before_flt == NULL || removed == NULL || archived == NULL)
	{
		return -1;
	}

	FILE *fp = fopen(in_name, "r");
	if (fp == NULL)
	{
		return -1;
	}

	char line[LINE_LEN];
	int read_ok = 0;

	while (fgets(line, sizeof(line), fp) != NULL)
	{
		Event ev;
		if (!parse_event(line, &ev))
		{
			continue;
		}

		if (!add_to_buffer(buffer, count, MAX_EVENTS, ev))
		{
			break;
		}

		read_ok++;
		(*received)++;

		if (should_archive(buffer, *count, MAX_EVENTS, ARCHIVE_TIME))
		{
			int rem_batch = 0;
			int bef_batch = *count;
			int wr_batch = archive_buffer(buffer, count, arch_name, 1, &rem_batch);
			if (wr_batch >= 0)
			{
				*before_flt += bef_batch;
				*removed += rem_batch;
				*archived += wr_batch;
			}
		}
	}

	fclose(fp);
	return read_ok;
}

int read_archive(char *filename, Event *arr, int max_size)
{
	if (filename == NULL || arr == NULL || max_size <= 0)
	{
		return -1;
	}

	FILE *fp = fopen(filename, "r");
	if (fp == NULL)
	{
		return -1;
	}

	char line[LINE_LEN];
	int count = 0;

	while (count < max_size && fgets(line, sizeof(line), fp) != NULL)
	{
		Event ev;
		if (parse_event(line, &ev))
		{
			arr[count] = ev;
			count++;
		}
	}

	fclose(fp);
	return count;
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
