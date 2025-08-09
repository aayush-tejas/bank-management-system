#include "bank.hpp"
#include <iostream>
#include <limits>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <ctime>
#include <algorithm>
#include <cstring>

using namespace std;

static string dataDir(){ return string("data"); }

static string centsToStr(long long c){
    bool neg = c<0; if (neg) c=-c;
    long long dollars = c/100; long long cents = c%100;
    std::ostringstream os; if (neg) os<<"-"; os<<dollars<<"."<<setw(2)<<setfill('0')<<cents; return os.str();
}

static long long readAmount(){
    double a; cin >> a; cin.ignore(numeric_limits<streamsize>::max(), '\n');
    long long cents = static_cast<long long>(std::llround(a*100.0));
    return cents;
}

int main(){
    CsvBankStore store(dataDir());
    BankService bank(store);
    bank.load();

    // Simple auth: username/password inline for demo
    struct User { string name; string role; } user;
    cout << "Login\nUsername (admin/teller): "; getline(cin, user.name);
    string pwd; cout << "Password (admin=admin, teller=teller): "; getline(cin, pwd);
    if (user.name=="admin" && pwd=="admin") user.role="admin";
    else if (user.name=="teller" && pwd=="teller") user.role="teller";
    else { cout << "Invalid credentials. Exiting.\n"; return 0; }

    while (true){
        cout << "\n--- Bank Management System ---\n";
        cout << "1) Create account\n2) List accounts\n3) Deposit\n4) Withdraw\n5) Transfer\n6) History\n7) Close account\n8) Search (by holder)\n9) Save\n10) Exit\n> ";
        int choice; if(!(cin>>choice)){return 0;} cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (choice==1){
            if (user.role!="admin") { cout<<"Only admin can create accounts.\n"; continue; }
            string name, kind; cout<<"Holder name: "; getline(cin,name); cout<<"Kind (savings/current): "; getline(cin,kind);
            string id = bank.createAccount(name, kind);
            cout<<"Created with ID: "<<id<<"\n";
            bank.save(); // auto-save
        } else if (choice==2){
            auto list = bank.listAccounts();
            cout<<left<<setw(8)<<"#"<<setw(20)<<"Holder"<<setw(10)<<"Kind"<<setw(14)<<"Balance"<<"ID"<<"\n";
            int i=1; for (auto& a : list){
                cout<<left<<setw(8)<<i++<<setw(20)<<a.holderName<<setw(10)<<a.kind<<setw(14)<<centsToStr(a.balanceCents)<<a.id<<"\n";
            }
        } else if (choice==3){
            string id, note; cout<<"Account ID: "; getline(cin,id); cout<<"Amount: "; long long cents=readAmount(); cout<<"Note (optional): "; getline(cin,note);
            bool ok = bank.deposit(id,cents,note); cout<<(ok?"OK":"Failed")<<"\n"; if (ok) bank.save();
        } else if (choice==4){
            string id, note; cout<<"Account ID: "; getline(cin,id); cout<<"Amount: "; long long cents=readAmount(); cout<<"Note (optional): "; getline(cin,note);
            bool ok = bank.withdraw(id,cents,note); cout<<(ok?"OK":"Failed")<<"\n"; if (ok) bank.save();
        } else if (choice==5){
            string from,to,note; cout<<"From ID: "; getline(cin,from); cout<<"To ID: "; getline(cin,to); cout<<"Amount: "; long long cents=readAmount(); cout<<"Note (optional): "; getline(cin,note);
            bool ok = bank.transfer(from,to,cents,note); cout<<(ok?"OK":"Failed")<<"\n"; if (ok) bank.save();
        } else if (choice==6){
            string id; cout<<"Account ID: "; getline(cin,id);
            auto h = bank.history(id, 20);
            cout<<left<<setw(20)<<"Time"<<setw(14)<<"Amount"<<setw(14)<<"Type"<<"Note"<<"\n";
            for (auto& t : h){
                char buf[32]; std::tm* tmv = std::localtime(&t.timestamp);
                if (tmv) { strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tmv); }
                else { strncpy(buf, "-", sizeof(buf)); buf[sizeof(buf)-1]='\0'; }
                cout<<setw(20)<<buf<<setw(14)<<centsToStr(t.amountCents)<<setw(14)<<t.type<<t.note<<"\n";
            }
        } else if (choice==7){
            if (user.role!="admin") { cout<<"Only admin can close accounts.\n"; continue; }
            string id; cout<<"Account ID: "; getline(cin,id); bool ok = bank.closeAccount(id); cout<<(ok?"OK":"Failed")<<"\n"; if (ok) bank.save();
        } else if (choice==8){
            string q; cout<<"Query (holder substring, case-insensitive): "; getline(cin,q);
            string ql = q; transform(ql.begin(), ql.end(), ql.begin(), ::tolower);
            auto list = bank.listAccounts(); int i=1; cout<<left<<setw(8)<<"#"<<setw(20)<<"Holder"<<setw(10)<<"Kind"<<setw(14)<<"Balance"<<"ID"<<"\n";
            for (auto& a : list){
                string h = a.holderName; transform(h.begin(), h.end(), h.begin(), ::tolower);
                if (h.find(ql)!=string::npos){
                    cout<<left<<setw(8)<<i++<<setw(20)<<a.holderName<<setw(10)<<a.kind<<setw(14)<<centsToStr(a.balanceCents)<<a.id<<"\n";
                }
            }
        } else if (choice==9){
            cout<<(bank.save()?"Saved":"Save failed")<<"\n";
        } else if (choice==10){
            bank.save();
            cout<<"Bye\n"; break;
        }
    }
}
