#include "bank.hpp"
#include <sstream>
#include <fstream>
#include <iomanip>
#include <random>
#include <algorithm>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

using namespace std;

static string joinPath(const string& a, const string& b){
#ifdef _WIN32
    if (!a.empty() && (a.back()=='\\' || a.back()=='/')) return a + b;
    return a + "\\" + b;
#else
    if (!a.empty() && a.back()=='/') return a + b;
    return a + "/" + b;
#endif
}

// Simple UUID-like generator
// CSV helpers (RFC4180-ish: wrap with quotes, double internal quotes)
static string csvEscape(const string& s){
    bool need = false;
    for (char c: s){ if (c==',' || c=='"' || c=='\n' || c=='\r') { need=true; break; } }
    if (!need) return s;
    string out = "\"";
    for (char c: s){ out += (c=='"' ? string("\"") : string(1,c)); }
    out += '"';
    return out;
}

static vector<string> csvParseLine(const string& line){
    vector<string> cols; string cur; bool inq=false; size_t i=0; 
    while (i<line.size()){
        char c = line[i++];
        if (inq){
            if (c=='"'){
                if (i<line.size() && line[i]=='"'){ cur.push_back('"'); ++i; }
                else inq=false;
            } else { cur.push_back(c); }
        } else {
            if (c==','){ cols.push_back(cur); cur.clear(); }
            else if (c=='"'){ inq=true; }
            else if (c=='\r') { /* skip */ }
            else { cur.push_back(c); }
        }
    }
    cols.push_back(cur);
    return cols;
}

string BankService::makeId(){
    static random_device rd; static mt19937_64 gen(rd());
    uniform_int_distribution<uint64_t> dis;
    uint64_t a = dis(gen), b = dis(gen);
    stringstream ss; ss<<hex<<setw(16)<<setfill('0')<<a<<setw(16)<<b; return ss.str();
}

time_t BankService::now(){
    return time(nullptr);
}

CsvBankStore::CsvBankStore(const string& dirPath): dir(dirPath) {}

static void ensureDir(const string& path){
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0775);
#endif
}

bool CsvBankStore::load(unordered_map<string, Account>& outAcc,
                        vector<Transaction>& outTxs){
    ensureDir(dir);

    // accounts.csv: id,holder,kind,balanceCents,closed
    string aPath = joinPath(dir, "accounts.csv");
    ifstream af(aPath);
    if (af.good()){
        string line; getline(af, line); // header
        while (getline(af, line)){
            if(line.empty()) continue;
            vector<string> cols = csvParseLine(line);
            if (cols.size()<5) continue;
            string id = cols[0];
            string holder = cols[1];
            string kind = cols[2];
            string balStr = cols[3];
            string closedStr = cols[4];
            Account acc; 
            acc.id = id; 
            acc.holderName = holder; 
            acc.kind = kind; 
            acc.balanceCents = stoll(balStr); 
            acc.closed = (closedStr=="1");
            outAcc[id] = acc;
        }
    }

    // transactions.csv: id,accountId,timestamp,type,amountCents,note
    string tPath = joinPath(dir, "transactions.csv");
    ifstream tf(tPath);
    if (tf.good()){
        string line; getline(tf, line); // header
        while (getline(tf, line)){
            if(line.empty()) continue;
            vector<string> cols = csvParseLine(line);
            if (cols.size()<6) continue;
            string id = cols[0];
            string accId = cols[1];
            string tsStr = cols[2];
            string type = cols[3];
            string amountStr = cols[4];
            string note = cols[5];
            Transaction tx; tx.id=id; tx.accountId=accId; tx.timestamp=(time_t)stoll(tsStr); tx.type=type; tx.amountCents=stoll(amountStr); tx.note=note;
            outTxs.push_back(tx);
        }
    }

    return true;
}

bool CsvBankStore::save(const unordered_map<string, Account>& inAcc,
                        const vector<Transaction>& inTxs){
    ensureDir(dir);

    string aPath = joinPath(dir, "accounts.csv");
    ofstream af(aPath, ios::trunc);
    af << "id,holder,kind,balanceCents,closed\n";
    for (auto& kv : inAcc){
        const auto& a = kv.second;
        af << csvEscape(a.id) << ','
           << csvEscape(a.holderName) << ','
           << csvEscape(a.kind) << ','
           << csvEscape(to_string(a.balanceCents)) << ','
           << csvEscape(a.closed?"1":"0") << "\n";
    }

    string tPath = joinPath(dir, "transactions.csv");
    ofstream tf(tPath, ios::trunc);
    tf << "id,accountId,timestamp,type,amountCents,note\n";
    for (const auto& t : inTxs){
        tf << csvEscape(t.id) << ','
           << csvEscape(t.accountId) << ','
           << csvEscape(to_string((long long)t.timestamp)) << ','
           << csvEscape(t.type) << ','
           << csvEscape(to_string(t.amountCents)) << ','
           << csvEscape(t.note) << "\n";
    }

    return true;
}

BankService::BankService(BankStore& s): store(s){ }

bool BankService::load(){
    accounts.clear(); txs.clear();
    return store.load(accounts, txs);
}

bool BankService::save(){
    return store.save(accounts, txs);
}

string BankService::createAccount(const string& holderName, const string& kind){
    string id = makeId();
    Account a; 
    a.id = id; 
    a.holderName = holderName; 
    a.kind = kind; 
    a.balanceCents = 0; 
    a.closed = false;
    accounts[id] = a;
    return id;
}

bool BankService::closeAccount(const string& accountId){
    auto it = accounts.find(accountId);
    if (it==accounts.end()) return false;
    it->second.closed = true;
    return true;
}

bool BankService::getAccount(const string& accountId, Account& out) const{
    auto it = accounts.find(accountId);
    if (it==accounts.end()) return false;
    out = it->second;
    return true;
}

vector<Account> BankService::listAccounts(bool includeClosed) const{
    vector<Account> v; v.reserve(accounts.size());
    for (const auto& kv : accounts){
        if (!includeClosed && kv.second.closed) continue;
        v.push_back(kv.second);
    }
    sort(v.begin(), v.end(), [](const Account& a, const Account& b){return a.holderName < b.holderName;});
    return v;
}

bool BankService::deposit(const string& accountId, long long amountCents, const string& note){
    if (amountCents<=0) return false;
    auto it = accounts.find(accountId);
    if (it==accounts.end() || it->second.closed) return false;
    it->second.balanceCents += amountCents;
    txs.push_back(Transaction{ makeId(), accountId, now(), "deposit", amountCents, note });
    return true;
}

bool BankService::withdraw(const string& accountId, long long amountCents, const string& note){
    if (amountCents<=0) return false;
    auto it = accounts.find(accountId);
    if (it==accounts.end() || it->second.closed) return false;
    if (it->second.balanceCents < amountCents) return false;
    it->second.balanceCents -= amountCents;
    txs.push_back(Transaction{ makeId(), accountId, now(), "withdraw", amountCents, note });
    return true;
}

bool BankService::transfer(const string& fromId, const string& toId, long long amountCents, const string& note){
    if (fromId==toId) return false;
    if (amountCents<=0) return false;
    auto a = accounts.find(fromId); auto b = accounts.find(toId);
    if (a==accounts.end() || b==accounts.end()) return false;
    if (a->second.closed || b->second.closed) return false;
    if (a->second.balanceCents < amountCents) return false;
    a->second.balanceCents -= amountCents;
    b->second.balanceCents += amountCents;
    txs.push_back(Transaction{ makeId(), fromId, now(), "transfer-out", amountCents, note });
    txs.push_back(Transaction{ makeId(), toId,   now(), "transfer-in",  amountCents, note });
    return true;
}

vector<Transaction> BankService::history(const string& accountId, size_t limit) const{
    vector<Transaction> h;
    for (size_t i = txs.size(); i>0 && h.size()<limit; --i){
        const Transaction& t = txs[i-1];
        if (t.accountId == accountId) h.push_back(t);
    }
    return h;
}
