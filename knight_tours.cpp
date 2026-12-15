#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <new>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

using U = std::uint64_t;
using T = std::uint32_t;
using Clock = std::chrono::steady_clock;
static std::atomic<U> live_bytes{0}, peak_bytes{0};
// Count ordinary C++ heap allocations, including temporary rehash buffers.
struct alignas(std::max_align_t) Header { std::size_t size; };
void* operator new(std::size_t n) {
    if (!n) n = 1;
    if (n > (U{12} << 30)) throw std::bad_alloc();
    const U now = live_bytes.fetch_add(n + sizeof(Header)) + n + sizeof(Header);
    if (now > (U{12} << 30)) {
        live_bytes.fetch_sub(n + sizeof(Header));
        throw std::bad_alloc();
    }
    auto* p = static_cast<Header*>(std::malloc(n + sizeof(Header)));
    if (!p) {
        live_bytes.fetch_sub(n + sizeof(Header));
        throw std::bad_alloc();
    }
    p->size = n + sizeof(Header);
    U old = peak_bytes.load();
    while (old < now && !peak_bytes.compare_exchange_weak(old, now)) {}
    return p + 1;
}
void operator delete(void* p) noexcept {
    if (p) {
        auto* h = static_cast<Header*>(p) - 1;
        live_bytes.fetch_sub(h->size);
        std::free(h);
    }
}
void operator delete(void* p, std::size_t) noexcept { ::operator delete(p); }
void* operator new[](std::size_t n) { return ::operator new(n); }
void operator delete[](void* p) noexcept { ::operator delete(p); }
void operator delete[](void* p, std::size_t) noexcept { ::operator delete(p); }

static void stage(const char* name, Clock::time_point t) {
    std::cerr << name << " ms=" << std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-t).count()
              << " peak_heap_bytes=" << peak_bytes.load() << '\n';
}
static U add(U a, U b) {
    if (b > std::numeric_limits<U>::max()-a) throw std::overflow_error("count overflow");
    return a+b;
}
static U mul(U a, U b) {
    if (b && a > std::numeric_limits<U>::max()/b) throw std::overflow_error("count overflow");
    return a*b;
}
static int pop(U& m) { int i=std::countr_zero(m); m &= m-1; return i; }
static U bit(int i) { return U{1} << i; }
static U mask(int n) { return n==64 ? ~U{0} : bit(n)-1; }
static bool knight(int a, int b, int w) {
    int x=std::abs(a/w-b/w), y=std::abs(a%w-b%w);
    return x*y==2;
}
static U mix(U x) {
    x ^= x>>30; x *= 0xbf58476d1ce4e5b9ULL;
    x ^= x>>27; x *= 0x94d049bb133111ebULL;
    return x^(x>>31);
}
struct Edge { int a,b; };
struct Paths {
    std::array<unsigned char,64> degree{}, mate{};
    struct Undo { int a,b,x,y; };
    Paths() { for(int i=0;i<64;++i) mate[i]=static_cast<unsigned char>(i); }
    bool push(int a,int b,Undo& u,bool close=false) {
        if(degree[a]==2 || degree[b]==2) return false;
        int x=mate[a], y=mate[b];
        if(x==b && !close) return false;
        u={a,b,x,y};
        ++degree[a]; ++degree[b];
        mate[x]=static_cast<unsigned char>(y); mate[y]=static_cast<unsigned char>(x);
        return true;
    }
    void undo(const Undo& u) {
        --degree[u.a]; --degree[u.b];
        mate[u.x]=static_cast<unsigned char>(u.a); mate[u.y]=static_cast<unsigned char>(u.b);
        mate[u.a]=static_cast<unsigned char>(u.x); mate[u.b]=static_cast<unsigned char>(u.y);
    }
};
struct Record { U pairing=0; T type=0, count=0; };
struct RecordTable {
    std::vector<Record> a=std::vector<Record>(1024);
    std::size_t used=0;
    std::size_t slot(T t,U p) const {
        std::size_t i=mix(p^mix(t))&(a.size()-1);
        while(a[i].count && (a[i].type!=t || a[i].pairing!=p)) i=(i+1)&(a.size()-1);
        return i;
    }
    void grow() {
        auto old=std::move(a); a.resize(old.size()*2);
        for(const auto& r:old) if(r.count) a[slot(r.type,r.pairing)]=r;
    }
    void insert(T t,U p) {
        if(used*4>=a.size()*3) grow();
        auto& r=a[slot(t,p)];
        if(!r.count) {r={p,t,1}; ++used;}
        else {
            if(r.count==std::numeric_limits<T>::max()) throw std::overflow_error("half multiplicity");
            ++r.count;
        }
    }
    std::vector<Record> finish() {
        std::vector<Record> v; v.reserve(used);
        for(const auto& r:a) if(r.count) v.push_back(r);
        std::vector<Record>().swap(a);
        std::sort(v.begin(),v.end(),[](auto x,auto y){return x.type<y.type;});
        return v;
    }
};
struct Half {
    int n,w,other;
    std::array<U,32> lower{};
    std::array<int,32> need{};
    Paths paths;
    RecordTable table;
    U covers=0;
    Half(int h,int width,int opposite):n(h*width),w(width),other(opposite) {
        for(int v=0;v<n;++v) {
            for(int u=0;u<v;++u) if(knight(v,u,w)) lower[v]|=bit(u);
            int cross=0;
            for(int u=0;u<other*w;++u) {
                int dx=v/w+u/w+1, dy=std::abs(v%w-u%w);
                if(dx*dy==2) ++cross;
            }
            need[v]=std::max(0,2-cross);
        }
    }
    void emit() {
        T t=0; U p=0;
        for(int v=0;v<std::min(n,2*w);++v) {
            int d=2-paths.degree[v];
            t|=T(d)<<(2*v);
            if(d) p|=U(paths.mate[v])<<(4*v);
        }
        if(!t) throw std::logic_error("empty boundary");
        table.insert(t,p); ++covers;
    }
    void visit(int v) {
        if(v<0) {emit(); return;}
        int d=paths.degree[v];
        if(d>=need[v]) visit(v-1);
        if(d==2) return;
        U m=lower[v];
        while(m) {
            int a=pop(m); Paths::Undo u;
            if(!paths.push(v,a,u)) continue;
            if(d+1>=need[v]) visit(v-1);
            if(d==0) {
                U k=m;
                while(k) {
                    int b=pop(k); Paths::Undo z;
                    if(paths.push(v,b,z)) {visit(v-1); paths.undo(z);}
                }
            }
            paths.undo(u);
        }
    }
    std::vector<Record> run() {
        visit(n-1);
        std::cerr<<"half covers="<<covers<<" signatures="<<table.used<<'\n';
        return table.finish();
    }
};
struct Group { T type, mirror; std::size_t first,last; };
static T mirrored(T t,int w) {
    T out=0;
    for(int i=0;i<2*w;++i) out|=((t>>(2*i))&3U)<<(2*(i/w*w+w-1-i%w));
    return out;
}
struct Groups {
    std::vector<Record> records;
    std::vector<Group> groups;
    std::vector<T> index;
    Groups(std::vector<Record> r,int w):records(std::move(r)) {
        for(std::size_t i=0,j;i<records.size();i=j) {
            j=i+1; while(j<records.size() && records[j].type==records[i].type) ++j;
            groups.push_back({records[i].type,mirrored(records[i].type,w),i,j});
        }
        std::size_t size=1; while(size<groups.size()*2+1) size*=2;
        index.resize(size);
        for(T i=0;i<groups.size();++i) {
            auto k=mix(groups[i].type)&(size-1);
            while(index[k]) k=(k+1)&(size-1);
            index[k]=i+1;
        }
    }
    const Group* find(T t) const {
        auto k=mix(t)&(index.size()-1);
        while(index[k]) {
            const auto& g=groups[index[k]-1];
            if(g.type==t) return &g;
            k=(k+1)&(index.size()-1);
        }
        return nullptr;
    }
};
struct Crossing { U edges; T right; };
struct Cut {
    int w,l,r;
    std::vector<Edge> edges;
    std::array<U,16> incident{};
    std::array<std::vector<std::vector<Crossing>>,2> patterns;
    std::array<int,16> digit{};
    Cut(int width,int left,int right):w(width),l(std::min(left,2)*w),r(std::min(right,2)*w) {
        for(int a=0;a<l;++a) for(int b=0;b<r;++b) {
            if((a/w+b/w+1)*std::abs(a%w-b%w)==2) {
                incident[a]|=bit(static_cast<int>(edges.size())); edges.push_back({a,b});
            }
        }
        for(int c=0;c<2;++c) {
            int n=0;
            for(int a=0;a<l;++a) if((a/w+a%w)%2==c) digit[a]=n++;
            patterns[c].resize(std::size_t{1}<<(2*n));
            generate(c,0,0,0,0);
        }
    }
    static bool increment(T& right,int v) {
        T d=(right>>(2*v))&3U;
        if(d==2) return false;
        right+=T{1}<<(2*v); return true;
    }
    void generate(int c,int a,T left,T right,U used) {
        while(a<l && (a/w+a%w)%2!=c) ++a;
        if(a==l) {patterns[c][left].push_back({used,right});return;}
        generate(c,a+1,left,right,used);
        U m=incident[a];
        while(m) {
            int i=pop(m); T q=right;
            if(!increment(q,edges[i].b)) continue;
            T one=left|(T{1}<<(2*digit[a]));
            generate(c,a+1,one,q,used|bit(i));
            U k=m;
            while(k) {
                int j=pop(k); T s=q;
                if(increment(s,edges[j].b)) {
                    generate(c,a+1,left|(T{2}<<(2*digit[a])),s,used|bit(i)|bit(j));
                }
            }
        }
    }
    T code(T t,int c) const {
        T result=0;
        for(int a=0;a<l;++a) if((a/w+a%w)%2==c) result|=((t>>(2*a))&3U)<<(2*digit[a]);
        return result;
    }
};
struct StubMap {
    std::array<int,16> first{},second{};
    StubMap() {first.fill(-1); second.fill(-1);}
    void put(int v,int i) {if(first[v]<0) first[v]=i;else second[v]=i;}
};
struct Matching {
    U packed=0;
    std::array<unsigned char,32> next{};
    T count=0;
};
static void build_matchings(const Groups& gs,const Group& g,const StubMap& m,int k,
                            std::vector<Matching>& out) {
    out.clear();
    for(std::size_t i=g.first;i<g.last;++i) {
        const auto& rec=gs.records[i];
        Matching a; a.count=rec.count;
        T t=g.type;
        for(int v=0;t;++v,t>>=2) {
            int d=t&3U;
            if(!d) continue;
            int x=m.first[v], y=d==2?m.second[v]:m.first[(rec.pairing>>(4*v))&15U];
            a.next[x]=static_cast<unsigned char>(y);
            a.next[y]=static_cast<unsigned char>(x);
        }
        if(k<=16) for(int j=0;j<k;++j) a.packed|=U(a.next[j])<<(4*j);
        out.push_back(a);
    }
}
static bool single_cycle(const Matching& a,const Matching& b,int k) {
    int v=0;
    if(k<=16) {
        if(k>2) {
            constexpr U ones=0x1111111111111111ULL, high=0x8888888888888888ULL;
            U x=(a.packed^b.packed)|~mask(4*k);
            if((x-ones)&~x&high) return false;
        }
        for(int j=2;j<=k;j+=2) {
            v=(a.packed>>(4*v))&15U; v=(b.packed>>(4*v))&15U;
            if(!v) return j==k;
        }
    } else {
        for(int j=2;j<=k;j+=2) {
            v=b.next[a.next[v]];
            if(!v) return j==k;
        }
    }
    return false;
}
static int multiplicity(const Group& a,const Group& b,bool equal) {
    using Pair=std::pair<T,T>;
    std::array<Pair,4> p={Pair{a.type,b.type},Pair{a.mirror,b.mirror},
                          Pair{b.type,a.type},Pair{b.mirror,a.mirror}};
    int n=equal?4:2;
    int distinct=0;
    for(int i=0;i<n;++i) {
        if(p[i]<p[0]) return 0;
        bool seen=false;
        for(int j=0;j<i;++j) if(p[i]==p[j]) seen=true;
        if(!seen) ++distinct;
    }
    return distinct;
}
static U join_group(const Groups& left,const Groups& right,const Group& a,const Cut& cut,bool equal) {
    if(a.mirror<a.type) return 0;
    const auto& p=cut.patterns[0][cut.code(a.type,0)];
    const auto& q=cut.patterns[1][cut.code(a.type,1)];
    U total=0;
    std::vector<Matching> x,y;
    for(const auto& c:p) for(const auto& d:q) {
        T t=c.right|d.right;
        if(equal && t<a.type) continue;
        const auto* b=right.find(t);
        if(!b) continue;
        int mult=multiplicity(a,*b,equal);
        if(!mult) continue;
        U edges=c.edges|d.edges;
        int k=std::popcount(edges);
        if(!k || k%2) continue;
        StubMap lm,rm;
        for(int i=0;edges;++i) {
            const auto& e=cut.edges[pop(edges)];lm.put(e.a,i);rm.put(e.b,i);
        }
        build_matchings(left,a,lm,k,x);build_matchings(right,*b,rm,k,y);
        U subtotal=0;
        for(const auto& m:x) for(const auto& n:y) {
            if(single_cycle(m,n,k)) subtotal=add(subtotal,U(m.count)*n.count);
        }
        total=add(total,mul(subtotal,mult));
    }
    return total;
}
static U identity_count(int h,int w,unsigned threads) {
    auto t=Clock::now();
    int l=h/2,r=h-l;
    Groups left(Half(l,w,r).run(),w);
    stage("half_left",t); t=Clock::now();
    Groups right_owned(l==r?std::vector<Record>{}:Half(r,w,l).run(),w);
    const Groups& right=l==r?left:right_owned;
    stage("half_right",t); t=Clock::now();
    Cut cut(w,l,r);
    stage("crossing_patterns",t);t=Clock::now();
    std::atomic<std::size_t> next{0};
    std::vector<U> sums(threads);
    std::vector<std::exception_ptr> errors(threads);
    std::vector<std::jthread> workers;
    for(unsigned j=0;j<threads;++j) workers.emplace_back([&,j] {
        try {
            for(;;) {
                auto i=next.fetch_add(1);
                if(i>=left.groups.size()) break;
                sums[j]=add(sums[j],join_group(left,right,left.groups[i],cut,l==r));
            }
        } catch(...) {errors[j]=std::current_exception();}
    });
    workers.clear();
    U sum=0;
    for(unsigned j=0;j<threads;++j) {if(errors[j]) std::rethrow_exception(errors[j]);sum=add(sum,sums[j]);}
    stage("join",t);
    return sum;
}
using Perm=std::array<int,64>;
static std::vector<Perm> symmetries(int h,int w) {
    std::vector<Perm> p(h==w?8:4);
    for(int v=0;v<h*w;++v) {
        int x=v/w,y=v%w;
        p[0][v]=v; p[1][v]=x*w+w-1-y; p[2][v]=(h-1-x)*w+y;
        p[3][v]=(h-1-x)*w+w-1-y;
        if(h==w) {
            p[4][v]=y*w+x; p[5][v]=y*w+w-1-x;
            p[6][v]=(h-1-y)*w+x; p[7][v]=(h-1-y)*w+w-1-x;
        }
    }
    return p;
}
struct OrbitCounter {
    int n,selected=0;
    std::vector<std::vector<Edge>> orbits;
    std::vector<std::vector<int>> by_vertex;
    std::vector<int> reps;
    std::vector<int> contribution;
    Paths paths;
    U result=0;
    OrbitCounter(int h,int w,const Perm& p):n(h*w) {
        std::array<int,64> id;id.fill(-1);
        for(int v=0;v<n;++v) if(id[v]<0) {
            int k=static_cast<int>(reps.size()); reps.push_back(v);
            int u=v;do{id[u]=k;u=p[u];}while(u!=v);
        }
        by_vertex.resize(reps.size());
        std::array<U,64> seen{};
        for(int a=0;a<n;++a) for(int b=a+1;b<n;++b) if(knight(a,b,w)&&!(seen[a]&bit(b))) {
            std::vector<Edge> e;
            int x=a,y=b;
            do {
                int lo=std::min(x,y),hi=std::max(x,y);
                if(seen[lo]&bit(hi)) break;
                seen[lo]|=bit(hi);e.push_back({lo,hi}); x=p[x];y=p[y];
            } while(true);
            int owner=std::min(id[a],id[b]);
            int c=0; for(auto z:e) c+=(z.a==reps[owner])+(z.b==reps[owner]);
            by_vertex[owner].push_back(static_cast<int>(orbits.size()));
            contribution.push_back(c);orbits.push_back(std::move(e));
        }
    }
    void choose(int v,int j,int need) {
        if(!need) {visit(v+1);return;}
        const auto& list=by_vertex[v];
        for(int k=j;k<static_cast<int>(list.size());++k) {
            int id=list[k], c=contribution[id];
            if(c>need) continue;
            const auto& edges=orbits[id];
            std::array<Paths::Undo,8> undo;
            int i=0;
            for(auto e:edges) {
                if(!paths.push(e.a,e.b,undo[i],selected+1==n)) break;
                ++selected;++i;
            }
            if(i==static_cast<int>(edges.size())) choose(v,k+1,need-c);
            while(i) {paths.undo(undo[--i]);--selected;}
        }
    }
    void visit(int v) {
        if(v==static_cast<int>(reps.size())) {
            if(selected==n) result=add(result,1);
            return;
        }
        choose(v,0,2-paths.degree[reps[v]]);
    }
    U run() {visit(0);return result;}
};
struct Answer { U total, classes; bool operator==(const Answer&) const=default; };
static Answer count(int h,int w,unsigned threads) {
    if(h<w) std::swap(h,w);
    auto t=Clock::now();
    U total=identity_count(h,w,threads),sum=total;
    std::cerr<<"fixed[0]="<<total<<'\n';
    auto p=symmetries(h,w);
    for(std::size_t i=1;i<p.size();++i) {
        auto s=Clock::now();
        U fixed=OrbitCounter(h,w,p[i]).run();
        sum=add(sum,fixed);
        std::cerr<<"fixed["<<i<<"]="<<fixed<<'\n';stage("fixed_symmetry",s);
    }
    if(sum%p.size()) throw std::logic_error("nonintegral Burnside sum");
    stage("board_total",t);
    return {total,sum/p.size()};
}
// Independent oracle: walk individual Hamiltonian paths from a fixed corner.
// This does not use half signatures, edge orbits, or the primary graph builder.
struct Oracle {
    int h,w,n,last;
    std::array<U,64> adj{};
    std::array<int,64> path{};
    Answer answer{0,0};
    Oracle(int rows,int cols):h(rows),w(cols),n(h*w) {
        constexpr int dr[]={1,1,-1,-1,2,2,-2,-2},dc[]={2,-2,2,-2,1,-1,1,-1};
        for(int i=0;i<n;++i) for(int j=0;j<8;++j) {
            int r=i/w+dr[j],c=i%w+dc[j];
            if(r>=0&&r<h&&c>=0&&c<w) adj[i]|=U{1}<<(r*w+c);
        }
    }
    int transform(int v,int k) const {
        int r=v/w,c=v%w;
        switch(k) {
            case 0:return v;
            case 1:return r*w+w-1-c;
            case 2:return (h-1-r)*w+c;
            case 3:return (h-1-r)*w+w-1-c;
            case 4:return c*w+r;
            case 5:return c*w+w-1-r;
            case 6:return (h-1-c)*w+r;
            default:return (h-1-c)*w+w-1-r;
        }
    }
    bool canonical() const {
        for(int k=1;k<(h==w?8:4);++k) {
            int i=0;while(transform(path[i],k)!=0) ++i;
            int dir=transform(path[(i+1)%n],k)<transform(path[(i+n-1)%n],k)?1:-1;
            for(int j=1;j<n;++j) {
                int a=transform(path[(i+dir*j+n)%n],k);
                if(a<path[j]) return false;
                if(a>path[j]) break;
            }
        }
        return true;
    }
    void walk(int v,U remaining,int depth) {
        if(!remaining) {
            if(v==last) {++answer.total;if(canonical()) ++answer.classes;}
            return;
        }
        U candidates=adj[v]&remaining;
        if(remaining!=(U{1}<<last)) candidates&=~(U{1}<<last);
        while(candidates) {
            int u=std::countr_zero(candidates);candidates&=candidates-1;
            U rest=remaining&~(U{1}<<u), scan=adj[v]&rest;
            bool ok=true;
            while(scan) {
                int z=std::countr_zero(scan);scan&=scan-1;
                if(std::popcount(adj[z]&remaining)<(z==last?1:2)) {ok=false;break;}
            }
            if(!ok) continue;
            if(rest && !(adj[u]&rest)) continue;
            path[depth]=u;walk(u,rest,depth+1);
        }
    }
    Answer run() {
        if(std::popcount(adj[0])!=2) throw std::logic_error("corner degree");
        U m=adj[0];int first=std::countr_zero(m);m&=m-1;last=std::countr_zero(m);
        U remaining=(U{1}<<n)-1;remaining&=~((U{1}<<0)|(U{1}<<first));
        path[0]=0;path[1]=first;
        U scan=remaining;
        while(scan) {
            int z=std::countr_zero(scan);scan&=scan-1;
            if(std::popcount(adj[z]&(remaining|(U{1}<<first)))<(z==last?1:2)) return answer;
        }
        walk(first,remaining,2);return answer;
    }
};
static void print(Answer a) {
    std::cout<<"closed_tours="<<a.total<<"\nup_to_symmetry="<<a.classes<<'\n';
}
int main(int argc,char** argv) {
    try {
        int h=8,w=8;bool cross=false;
        unsigned threads=std::max(1U,std::min(16U,std::thread::hardware_concurrency()));
        for(int i=1;i<argc;++i) {
            std::string arg=argv[i];
            if(arg=="--board"&&i+2<argc) {h=std::stoi(argv[++i]);w=std::stoi(argv[++i]);}
            else if(arg=="--threads"&&i+1<argc) {
                int t=std::stoi(argv[++i]);if(t<1||t>64) throw std::invalid_argument("threads 1..64");
                threads=static_cast<unsigned>(t);
            } else if(arg=="--crosscheck") cross=true;
            else throw std::invalid_argument("usage: knight_tours [--board R C] [--threads N] [--crosscheck]");
        }
        if(h<3||h>8||w<3||w>8) throw std::invalid_argument("board dimensions 3..8");
        if(cross) {
            for(int r=3;r<=8;++r) for(int c=3;c<=8;++c) if(r*c<=36) {
                auto a=count(r,c,threads);auto t=Clock::now();auto b=Oracle(r,c).run();stage("oracle",t);
                std::cout<<r<<'x'<<c<<" primary="<<a.total<<','<<a.classes<<" oracle="<<b.total<<','<<b.classes
                         <<(a==b?" OK":" MISMATCH")<<std::endl;
                if(!(a==b)) return 1;
            }
            return 0;
        }
        print(count(h,w,threads));return 0;
    } catch(const std::exception& e) {std::cerr<<"error: "<<e.what()<<'\n';return 1;}
}
