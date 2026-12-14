#include <iostream>
#include <vector>
#include <string>
#include <limits>
using namespace std;
struct Patient { int id,age,severity,bed; string name,diagnosis,note; };
class MaxHeap {
    vector<Patient> a;
    void up(int i){while(i>0){int p=(i-1)/2;if(a[p].severity>=a[i].severity)break;swap(a[p],a[i]);i=p;}}
    void down(int i){while(true){int l=2*i+1,r=l+1,b=i;if(l<(int)a.size()&&a[l].severity>a[b].severity)b=l;if(r<(int)a.size()&&a[r].severity>a[b].severity)b=r;if(b==i)break;swap(a[i],a[b]);i=b;}}
public:
    bool empty()const{return a.empty();}
    void push(Patient p){a.push_back(p);up((int)a.size()-1);}
    Patient pop(){Patient p=a[0];a[0]=a.back();a.pop_back();if(!a.empty())down(0);return p;}
};
class PatientQueue {
    struct Node{Patient p;Node*next;Node(Patient x):p(x),next(nullptr){}};
    Node *front=nullptr,*rear=nullptr;
public:
    ~PatientQueue(){while(front){Node*t=front;front=front->next;delete t;}}
    bool empty()const{return !front;}
    void push(Patient p){Node*n=new Node(p);if(!rear)front=rear=n;else{rear->next=n;rear=n;}}
    Patient pop(){Node*t=front;Patient p=t->p;front=front->next;if(!front)rear=nullptr;delete t;return p;}
};
class WardList {
    struct Node{Patient p;Node*prev,*next;Node(Patient x):p(x),prev(nullptr),next(nullptr){}};
    Node*head=nullptr,*tail=nullptr;
public:
    ~WardList(){while(head){Node*t=head;head=head->next;delete t;}}
    bool bedUsed(int b){for(Node*n=head;n;n=n->next)if(n->p.bed==b)return true;return false;}
    bool add(Patient p){if(bedUsed(p.bed))return false;Node*n=new Node(p);if(!tail)head=tail=n;else{tail->next=n;n->prev=tail;tail=n;}return true;}
    Patient* find(int id){for(Node*n=head;n;n=n->next)if(n->p.id==id)return &n->p;return nullptr;}
    bool remove(int id){Node*n=head;while(n&&n->p.id!=id)n=n->next;if(!n)return false;if(n->prev)n->prev->next=n->next;else head=n->next;if(n->next)n->next->prev=n->prev;else tail=n->prev;delete n;return true;}
    void display(){for(Node*n=head;n;n=n->next)cout<<"ID "<<n->p.id<<" | "<<n->p.name<<" | Bed "<<n->p.bed<<" | "<<n->p.note<<"\n";if(!head)cout<<"No admitted patients.\n";}
};
struct NoteChange{int id;string old;};
class UndoStack {
    struct Node{NoteChange x;Node*next;Node(NoteChange v,Node*n):x(v),next(n){}};
    Node*top=nullptr;
public:
    ~UndoStack(){while(top){Node*t=top;top=top->next;delete t;}}
    void push(NoteChange x){top=new Node(x,top);}
    bool empty(){return !top;}
    NoteChange pop(){Node*t=top;NoteChange x=t->x;top=t->next;delete t;return x;}
};
int getInt(string prompt,int lo,int hi){int x;while(true){cout<<prompt;if(cin>>x&&x>=lo&&x<=hi){cin.ignore(numeric_limits<streamsize>::max(),'\n');return x;}cout<<"Invalid input.\n";cin.clear();cin.ignore(numeric_limits<streamsize>::max(),'\n');}}
string getText(string prompt){string s;do{cout<<prompt;getline(cin,s);}while(s.empty());return s;}
int main(){
 MaxHeap emergency;PatientQueue opd;WardList ward;UndoStack history;int nextId=1001;Patient last{};bool hasLast=false;
 while(true){cout<<"\n=== EMERGENCY HOSPITAL TRIAGE ===\n1 Register Emergency\n2 Register OPD\n3 Call Next Patient\n4 Admit Last Called\n5 View Ward\n6 Update Medical Note\n7 Undo Note Update\n8 Discharge Patient\n9 Exit\n";
 int c=getInt("Choice: ",1,9);
 if(c==1||c==2){Patient p{};p.id=nextId++;p.name=getText("Name: ");p.age=getInt("Age (1-120): ",1,120);p.diagnosis=getText("Diagnosis: ");p.severity=c==1?getInt("Severity (1-10): ",1,10):0;p.note="No note";if(c==1)emergency.push(p);else opd.push(p);cout<<"Registered. Patient ID: "<<p.id<<"\n";}
 else if(c==3){if(!emergency.empty()){last=emergency.pop();hasLast=true;}else if(!opd.empty()){last=opd.pop();hasLast=true;}else{cout<<"No waiting patients.\n";hasLast=false;}if(hasLast)cout<<"Called: "<<last.name<<" (ID "<<last.id<<")\n";}
 else if(c==4){if(!hasLast){cout<<"Call a patient first.\n";continue;}int b=getInt("Bed (1-500): ",1,500);last.bed=b;if(ward.add(last)){cout<<"Admitted.\n";hasLast=false;}else cout<<"Bed occupied.\n";}
 else if(c==5)ward.display();
 else if(c==6){int id=getInt("Patient ID: ",1,1000000000);Patient*p=ward.find(id);if(!p){cout<<"Not found.\n";continue;}history.push({id,p->note});p->note=getText("New note: ");cout<<"Updated.\n";}
 else if(c==7){if(history.empty()){cout<<"Nothing to undo.\n";continue;}auto x=history.pop();Patient*p=ward.find(x.id);if(p){p->note=x.old;cout<<"Undo complete.\n";}else cout<<"Patient no longer admitted.\n";}
 else if(c==8){int id=getInt("Patient ID: ",1,1000000000);cout<<(ward.remove(id)?"Discharged.\n":"Patient not found.\n");}
 else return 0;
 }
}