#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cctype>
#include <array>
#include <string_view>

// Путь и имя файла для сохранения логов.
static std::FILE* log_fp = nullptr;

// Лимиты (при желании можно увеличить, память выделяется статически в .bss)
static constexpr size_t MAX_DOMAINS = 4096;
static constexpr size_t MAX_DOMAIN_LEN = 256;

// Список целевых доменов (с завершающей точкой, как возвращает Unbound)
static char DOMAINS_STORAGE[MAX_DOMAINS][MAX_DOMAIN_LEN];
static std::array<std::string_view, MAX_DOMAINS> TARGET_DOMAINS;
static size_t TARGET_DOMAINS_COUNT = 0;


// Загрузка списка доменов для обхода из файла, указанного в server: env: MOD_DOMAINS_FILE
static bool load_domains_from_file(const char* filepath) {
    if (!filepath || *filepath == '\0') return false;

    std::FILE* fp = std::fopen(filepath, "r");
    if (!fp) return false;

    TARGET_DOMAINS_COUNT = 0;
    std::array<char, 512> line_buf;


    while (std::fgets(line_buf.data(), static_cast<int>(line_buf.size()), fp)) {
        std::string_view sv(line_buf.data());

        // Обрезаем пробелы и переводы строк с начала и с конца
        size_t start = sv.find_first_not_of(" \t\r\n");
        if (start == std::string_view::npos) continue;
        size_t end = sv.find_last_not_of(" \t\r\n");
        sv = sv.substr(start, end - start + 1);

        // Пропускаем пустые строки и комментарии
        if (sv.empty() || sv.front() == '#') continue;

        // Отрезаем префиксы "*." или "."
        if (sv.size() >= 2 && sv.front() == '*' && sv.at(1) == '.') {
            sv.remove_prefix(2);
        } else if (sv.front() == '.') {
            sv.remove_prefix(1);
        }

        if (sv.empty()) continue;

        bool has_trailing_dot = (sv.back() == '.');
        size_t final_len = sv.size() + (has_trailing_dot ? 0 : 1);

        if (final_len >= MAX_DOMAIN_LEN || TARGET_DOMAINS_COUNT >= MAX_DOMAINS) {
            continue;
        }

        // Копируем в статический буфер и гарантируем точку в конце
        char* dst = DOMAINS_STORAGE[TARGET_DOMAINS_COUNT];
        std::memcpy(dst, sv.data(), sv.size());
        if (!has_trailing_dot) {
            dst[sv.size()] = '.';
        }
        dst[final_len] = '\0';

        TARGET_DOMAINS[TARGET_DOMAINS_COUNT] = std::string_view(dst, final_len);
        ++TARGET_DOMAINS_COUNT;
    }

    std::fclose(fp);
    return TARGET_DOMAINS_COUNT > 0;
}




// Проверка без учёта регистра, является ли qname самим доменом из списка или его поддоменом
static bool is_target_domain(std::string_view qname) {
    if (qname.empty()) return false;

    for (std::string_view target : TARGET_DOMAINS) {
        if (qname.size() < target.size()) continue;

        // Проверяем строгое совпадение либо наличие точки перед суффиксом (*.domain.com.)
        size_t offset = qname.size() - target.size();
        if (offset > 0 && qname[offset - 1] != '.') {
            continue;
        }

        // Сравниваем хвост строки без учёта регистра (DNS-имена могут быть в разном регистре)
        bool match = true;
        for (size_t i = 0; i < target.size(); ++i) {
            unsigned char c1 = static_cast<unsigned char>(qname[offset + i]);
            unsigned char c2 = static_cast<unsigned char>(target[i]);
            if (std::tolower(c1) != std::tolower(c2)) {
                match = false;
                break;
            }
        }

        if (match) return true;
    }

    return false;
}











extern "C" {

int cpp_init(void) {
    const char* domains_path = std::getenv("MOD_DOMAINS_FILE");
    if (!load_domains_from_file(domains_path)) {
        return 0; // Unbound выведет ошибку инициализации, если файл не найден или пуст
    }

    log_fp = std::fopen("/tmp/unbound_resolved.log", "a");
    return log_fp ? 1 : 0;
}

void cpp_deinit(void) {
    if (log_fp) {
        std::fclose(log_fp);
        log_fp = nullptr;
    }
}

void cpp_on_resolved(const char* qname, const char* ip) {
    if (!log_fp || !qname || !ip) return;

    // Фильтруем: пропускаем всё, что не входит в TARGET_DOMAINS
    if (!is_target_domain(qname)) return;

    std::fprintf(log_fp, "QUERY: %s -> IP: %s\n", qname, ip);
    std::fflush(log_fp);
}

}
