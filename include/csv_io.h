#ifndef ATG_ENGINE_SIM_CSV_IO_H
#define ATG_ENGINE_SIM_CSV_IO_H

#include <fstream>
#include <string>
#include <vector>

namespace atg_csv {
    class CsvData {
    public:
        int m_columns = 0;
        int m_rows = 0;

        void initialize() {
            m_columns = 0;
            m_rows = 0;
            m_cells.clear();
        }

        void destroy() {
            m_cells.clear();
            m_columns = 0;
            m_rows = 0;
        }

        void write(const char *value) {
            m_cells.emplace_back(value ? value : "");
        }

        void writeCsv(const char *fname, const char * = nullptr, char delimiter = ',') const {
            if (!fname) return;
            std::ofstream out(fname, std::ios::trunc);
            if (!out.is_open() || m_columns <= 0) return;

            for (size_t i = 0; i < m_cells.size(); ++i) {
                if (i > 0 && (i % static_cast<size_t>(m_columns)) != 0) {
                    out << delimiter;
                }
                out << m_cells[i];
                if (((i + 1) % static_cast<size_t>(m_columns)) == 0) {
                    out << '\n';
                }
            }
        }

    private:
        std::vector<std::string> m_cells;
    };
}

#endif /* ATG_ENGINE_SIM_CSV_IO_H */
