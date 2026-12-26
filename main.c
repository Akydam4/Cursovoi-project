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

	printf("Программа формирования и анализа архива событий (вариант 40)\n");
	printf("Система резервирования. Регламент архивации: 2 часа (%d мин)\n", ARCHIVE_TIME);

	while (choice != 0)
	{
		printf("\nМеню:\n");
		printf("1 - Загрузить сообщения из файла\n");
		printf("2 - Ввести сообщение вручную\n");
		printf("3 - Показать оперативный буфер\n");
		printf("4 - Архивировать текущий буфер\n");
		printf("5 - Найти ближайшую запись по числу копий\n");
		printf("6 - Показать архив и статистику\n");
		printf("7 - Очистить буфер и архив\n");
		printf("0 - Выход\n");
		printf("Выберите операцию: ");

		if (!read_line(line, LINE_LEN))
		{
			break;
		}

		if (sscanf(line, "%d", &choice) != 1)
		{
			printf("Некорректный ввод пункта меню\n");
			choice = -1;
			continue;
		}

		if (choice == 1)
		{
			printf("Введите имя файла (пустая строка - %s): ", in_file);
			if (read_line(line, LINE_LEN) && line[0] != '\0')
			{
				strcpy(in_file, line);
			}

			int prev_rem = total_removed;
			int prev_arch = total_archived;
			int read_cnt = load_from_file(in_file, arch_file, buffer, &buf_count,
				&total_received, &total_before, &total_removed, &total_archived);

			if (read_cnt < 0)
			{
				printf("Ошибка работы с файлом %s или архивом %s\n", in_file, arch_file);
			}
			else
			{
				printf("Прочитано сообщений: %d\n", read_cnt);
				printf("Удалено дубликатов: %d\n", total_removed - prev_rem);
				printf("Записано в архив: %d\n", total_archived - prev_arch);
				printf("Осталось в буфере: %d\n", buf_count);
			}
		}
		else if (choice == 2)
		{
			Event ev;
			printf("Введите сообщение (час:минута узел копии сбои): ");
			if (!read_line(line, LINE_LEN) || !parse_event(line, &ev))
			{
				printf("Ошибка в формате сообщения\n");
			}
			else if (!add_to_buffer(buffer, &buf_count, MAX_EVENTS, ev))
			{
				printf("Буфер переполнен\n");
			}
			else
			{
				total_received++;
				printf("Запись добавлена. В буфере: %d\n", buf_count);

				if (should_archive(buffer, buf_count, MAX_EVENTS, ARCHIVE_TIME))
				{
					int rem_now = 0;
					int bef_now = buf_count;
					int wr_now = archive_buffer(buffer, &buf_count, arch_file, 1, &rem_now);
					if (wr_now >= 0)
					{
						total_before += bef_now;
						total_removed += rem_now;
						total_archived += wr_now;
						printf("Сработал регламент 2 часа. Записано в архив: %d, удалено дубликатов: %d\n",
							wr_now, rem_now);
					}
				}
			}
		}
		else if (choice == 3)
		{
			printf("\nОперативный буфер (%d записей):\n", buf_count);
			print_events(buffer, buf_count);
			if (buf_count >= 2)
			{
				int diff = get_time_diff(buffer[0], buffer[buf_count - 1]);
				printf("Прошло времени: %d мин из %d мин\n", diff, ARCHIVE_TIME);
			}
		}
		else if (choice == 4)
		{
			if (buf_count <= 0)
			{
				printf("Буфер пуст\n");
			}
			else
			{
				int rem_now = 0;
				int bef_now = buf_count;
				int wr_now = archive_buffer(buffer, &buf_count, arch_file, 1, &rem_now);
				if (wr_now >= 0)
				{
					total_before += bef_now;
					total_removed += rem_now;
					total_archived += wr_now;
					printf("Буфер обработан. Удалено дубликатов: %d, записано в архив: %d\n",
						rem_now, wr_now);
				}
				else
				{
					printf("Ошибка записи в файл %s\n", arch_file);
				}
			}
		}
		else if (choice == 5)
		{
			int mode = 0;
			printf("Где искать (1 - в архиве, 2 - в буфере): ");
			if (!read_line(line, LINE_LEN) || sscanf(line, "%d", &mode) != 1 || (mode != 1 && mode != 2))
			{
				printf("Некорректный выбор\n");
				continue;
			}

			Event *arr = buffer;
			int cnt = buf_count;
			if (mode == 1)
			{
				cnt = read_archive(arch_file, arch_list, MAX_ARCHIVE);
				arr = arch_list;
			}

			if (cnt <= 0)
			{
				printf("Нет записей для поиска\n");
				continue;
			}

			int target = 0;
			char extra;
			printf("Введите заданное число копий (backups): ");
			if (!read_line(line, LINE_LEN) || sscanf(line, "%d %c", &target, &extra) != 1 || target < 0)
			{
				printf("Некорректное значение\n");
				continue;
			}

			int idx = find_closest(arr, cnt, target);
			if (idx >= 0)
			{
				printf("Найденная запись:\n");
				print_events(&arr[idx], 1);
			}
		}
		else if (choice == 6)
		{
			printf("\nСтатистика:\n");
			printf("Получено сообщений: %d\n", total_received);
			printf("Записей до фильтрации: %d\n", total_before);
			printf("Отброшено дубликатов: %d\n", total_removed);
			printf("Записано в архив: %d\n", total_archived);
			printf("Сейчас в буфере: %d\n", buf_count);

			int arch_cnt = read_archive(arch_file, arch_list, MAX_ARCHIVE);
			printf("\nСодержимое файла %s:\n", arch_file);
			if (arch_cnt <= 0)
			{
				printf("Архив пуст\n");
			}
			else
			{
				print_events(arch_list, arch_cnt);
			}
		}
		else if (choice == 7)
		{
			buf_count = 0;
			total_received = 0;
			total_before = 0;
			total_removed = 0;
			total_archived = 0;
			write_archive(arch_file, buffer, 0, 0);
			printf("Буфер, архив и статистика очищены\n");
		}
		else if (choice == 0)
		{
			printf("Выход из программы\n");
		}
		else
		{
			printf("Некорректный выбор операции\n");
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
		if (fprintf(fp, "%02d:%02d %02d %d %d\n",
			arr[i].h, arr[i].m, arr[i].node, arr[i].backups, arr[i].failures) < 0)
		{
			fclose(fp);
			return -1;
		}
	}

	if (fclose(fp) != 0)
	{
		return -1;
	}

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
			if (wr_batch < 0)
			{
				fclose(fp);
				return -1;
			}
			*before_flt += bef_batch;
			*removed += rem_batch;
			*archived += wr_batch;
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
