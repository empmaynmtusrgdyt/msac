#include "include/ssh_log_gen.hpp"

using namespace std;

void generate_ssh_log(struct ssh_gen_state &s){
    ofstream out(path, ios::binary);
    if(!out.is_open()){
        cerr << "Error: cannot open output log file: " << path << endl;
        return;
    }

    const char* dates[] = {"2026-10-28", "2026-10-29", "2026-10-30"}; // набор дат
    const char* hosts[] = {"server-name", "node-1", "db-host"}; // набор хостов/серверов
    const char* pids[] = {"12450", "1024", "2048", "4096"}; // набор идентификаторов процесса
    const char* users[] = {"hacker", "admin", "deploy", "guest", "root"}; // набор юзеров
    const char* ips[] = {"203.0.113.5", "198.51.100.12", "192.0.2.88", "10.0.0.15"}; // набор айпишников
    const char* ports[] = {"51234", "40112", "58901", "33210"}; // набор портов

    const char* net_prefixes[] = {
        ": Failed password for invalid user ",
        ": Accepted publickey for "
    }; // фрагменты сообщений для сетевых сообщений

    const char* session_prefixes[] = {
        ": pam_unix(sshd:session): session opened for user ",
        ": pam_unix(sshd:session): session closed for user "
    }; // фрагменты сообщений для событий сессий

    const char* session_suffixes[] = {
        " by (uid=0)\n",
        "\n"
    }; // окончания для событий сессий

    mt19937_64 rng(seed); // 64-битный генератор случ чисел

    for(size_t i = 0; i < s.count_of_lines; i++){
        const char* date = dates[rng() % (sizeof(dates) / sizeof(dates[0]))]; // выбираем случ дату
        const char* host = hosts[rng() % (sizeof(hosts) / sizeof(hosts[0]))]; // выбираем случ хост
        const char* pid = pids[rng() % (sizeof(pids) / sizeof(pids[0]))]; // выбираем случ идентификатор процесса
        const char* user = users[rng() % (sizeof(users) / sizeof(users[0]))]; // выбираем случ юзера

        out << date << " " << host << " sshd[" << pid << "]"; // записываем в файл общую левую часть строки

        if(rng() % 2 == 0){ // с вероятностью 50% выбираем ветку сетевого события
            const char* prefix = net_prefixes[rng() % (sizeof(net_prefixes) / sizeof(net_prefixes[0]))]; // выбир случ префикс сетевого события
            const char* ip = ips[rng() % (sizeof(ips) / sizeof(ips[0]))]; // выбип случ айпишник
            const char* port = ports[rng() % (sizeof(ports) / sizeof(ports[0]))]; // выбир случ порт
            out << prefix << user << " from " << ip << " port " << port << " ssh2\n"; // дописываем остаток строки в файл
        } 
        else{ // иначе выбираем ветку события сессий
            const size_t idx = rng() % (sizeof(session_prefixes) / sizeof(session_prefixes[0])); // выбираем один индекс, чтобы префикс и суффикс сессии соответствовали друг другу
            out << session_prefixes[idx] << user << session_suffixes[idx]; // дописываем событие сессии, имя пользователя и нужный суффикс
        }

        if(!out.good()){ // проверяем поток после записи
            cerr << "Error: failed while writing to " << path << endl;
            return;
        }
    }
}