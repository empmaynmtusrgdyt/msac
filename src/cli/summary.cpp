#include "include/summary.hpp"
#include <iostream>
#include <iomanip>

using namespace std;

void print_summary(struct summary_state &s){
    cout << "[" << s.model << ", " << s.mode << "]\n";
    cout << "Size before: " << s.size_before << " bytes\n";
    cout << "Size after: " << s.size_after << " bytes\n";

    if(s.size_before > 0 && s.size_after > 0){
        const double k = static_cast<double>(s.size_before) / static_cast<double>(s.size_after); // кэф сжатия
        // если k > 1 - файл уменьшился
        // если k = 1 - файл не изменился
        // если k < 1 - файл стал больше исходного
        cout << "Compression factor: " << fixed << setprecision(4) << k << endl;
    }
    else{
        cout << "Compression factor is not applicable for empty file" << endl;
    }

    cout << "Execution time: " << fixed << setprecision(2) << s.execution_time << " ms\n";
}