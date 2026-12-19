/*
* Автор: Бердников Глеб
*/
/*
* Главный модуль программы: выбор режима командной строки или интерактивного
* меню и вызовы функций модулей app, interface и monitoring.
*/

#include "app.h"
#include "interface.h"
#include "monitoring.h"

#include <stdio.h>
#include <string.h>

/*
* Точка входа в программу: выбирает режим командной строки или интерактивное меню.
* argc, argv - параметры командной строки.
* Возвращает код завершения: 0 — успех, 1 — ошибка файла/данных, 2 — неверные аргументы.
*/
int main(int argc, char *argv[])
{
	AppSettings settings;
	char line[LINE_BUFFER_SIZE];
	int running = 1;
	int choice = 0;
	int result = 0;

	configure_console();
	init_default_settings(&settings);

	if (argc > 1) {
		if (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
			print_usage(argv[0]);
			double_array_destroy(&settings.q_values);
			return 0;
		}
		if (argc == 2 && argv[1][0] != '-') {
			if (strlen(argv[1]) >= MAX_PATH_LENGTH) {
				puts("Ошибка: слишком длинный путь к файлу.");
				double_array_destroy(&settings.q_values);
				return 2;
			}
			strcpy(settings.input_path, argv[1]);
			result = process_file(&settings);
			show_statistics(&settings);
			double_array_destroy(&settings.q_values);
			return result;
		}
		print_usage(argv[0]);
		double_array_destroy(&settings.q_values);
		return 2;
	}

	print_welcome();
	while (running) {
		print_settings(&settings);
		print_menu();
		printf("Выбор: ");
		if (!read_line(line, sizeof(line))) {
			puts("\nВвод завершён (EOF). Выход.");
			break;
		}
		if (!parse_menu_choice(line, &choice)) {
			puts("Неверный ввод. Введите номер пункта меню.");
			continue;
		}

		switch (choice) {
			/* обработка файла и накопление массива Q[] */
			case MENU_PROCESS_FILE:
				(void)process_file(&settings);
				break;
			/* изменение пути к входному файлу */
			case MENU_CHANGE_PATH:
				prompt_change_path(&settings);
				break;
			/* изменение параметров контроля */
			case MENU_CHANGE_CONTROL:
				prompt_change_control(&settings);
				break;
			/* переключение режима вывода */
			case MENU_TOGGLE_OUTPUT:
				toggle_output_mode(&settings);
				break;
			/* переключение режима обработки ошибок */
			case MENU_TOGGLE_ERRORS:
				toggle_error_mode(&settings);
				break;
			/* сброс настроек и очистка массива Q[] */
			case MENU_RESET:
				reset_settings(&settings);
				break;
			/* расчёт статистики по накопленному массиву Q[] */
			case MENU_STATISTICS:
				show_statistics(&settings);
				break;
			/* завершение работы программы */
			case MENU_EXIT:
				puts("Работа программы завершена.");
				running = 0;
				break;
			/* неизвестный пункт меню */
			default:
				puts("Неверный ввод. Введите номер пункта меню.");
				break;
		}

		if (interface_input_eof()) {
			puts("\nВвод завершён (EOF). Выход.");
			break;
		}
	}
	double_array_destroy(&settings.q_values);
	return 0;
}
