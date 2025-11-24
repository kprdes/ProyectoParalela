#include <iostream>
#include <vector>
#include <map>
#include <tuple>
#include <algorithm>
#include <omp.h>

using namespace std;

enum Type { EMPTY, ROCK, RABBIT, FOX };

class Cell {
public:
    Type type;
    int genProc;
    int hunger;
    Cell(Type t=EMPTY, int p=0, int h=0) {
        type = t; genProc = p; hunger = h;
    }
};

class Ecosystem {
private:
    int R, C;
    int N_GEN;
    int GEN_PROC_RABBITS, GEN_PROC_FOXES, GEN_FOOD_FOXES;
    vector<vector<Cell>> grid;
    int dx[4] = {-1,0,1,0};
    int dy[4] = {0,1,0,-1};

public:
    Ecosystem(int r,int c,int ngen,int pr,int pf,int ff) 
        : R(r), C(c), N_GEN(ngen), GEN_PROC_RABBITS(pr), 
          GEN_PROC_FOXES(pf), GEN_FOOD_FOXES(ff) {
        grid.assign(R, vector<Cell>(C));
    }

    void placeObject(string obj,int x,int y){
        if(obj=="ROCK") grid[x][y]=Cell(ROCK);
        else if(obj=="RABBIT") grid[x][y]=Cell(RABBIT);
        else if(obj=="FOX") grid[x][y]=Cell(FOX);
    }

    void printGrid(){
        for(int i=0;i<R;i++){
            for(int j=0;j<C;j++){
                if(grid[i][j].type==EMPTY) cout<<" ";
                else if(grid[i][j].type==ROCK) cout<<"*";
                else if(grid[i][j].type==RABBIT) cout<<"R";
                else if(grid[i][j].type==FOX) cout<<"F";
            }
            cout<<"\n";
        }
    }

    vector<pair<int,int>> candidatesEmpty(int x,int y){
        vector<pair<int,int>> v;
        for(int k=0;k<4;k++){
            int nx=x+dx[k], ny=y+dy[k];
            if(nx>=0 && nx<R && ny>=0 && ny<C && grid[nx][ny].type==EMPTY)
                v.push_back({nx,ny});
        }
        return v;
    }

    vector<pair<int,int>> candidatesRabbit(int x,int y){
        vector<pair<int,int>> v;
        for(int k=0;k<4;k++){
            int nx=x+dx[k], ny=y+dy[k];
            if(nx>=0 && nx<R && ny>=0 && ny<C && grid[nx][ny].type==RABBIT)
                v.push_back({nx,ny});
        }
        return v;
    }

    pair<int,int> selectRule(const vector<pair<int,int>>& v,int gen,int x,int y){
        if(v.empty()) return {x,y};
        int idx = (gen + x + y) % v.size();
        return v[idx];
    }

    void printFinalState() {
        vector<tuple<string,int,int>> out;
        for(int i=0;i<R;i++){
            for(int j=0;j<C;j++){
                if(grid[i][j].type==ROCK) out.push_back({"ROCK",i,j});
                else if(grid[i][j].type==RABBIT) out.push_back({"RABBIT",i,j});
                else if(grid[i][j].type==FOX) out.push_back({"FOX",i,j});
            }
        }
        
        cout << GEN_PROC_RABBITS << " " << GEN_PROC_FOXES << " " 
             << GEN_FOOD_FOXES << " " << N_GEN << " " << R << " " 
             << C << " " << out.size() << "\n";
        
        sort(out.begin(), out.end(), [](auto &a, auto &b){
            if(get<0>(a) != get<0>(b)) {
                if(get<0>(a)=="FOX") return false;
                if(get<0>(b)=="FOX") return true;
                return get<0>(a) < get<0>(b);
            }
            if(get<1>(a) != get<1>(b)) return get<1>(a) < get<1>(b);
            return get<2>(a) < get<2>(b);
        });
        
        for(auto &e : out){
            cout << get<0>(e) << " " << get<1>(e) << " " << get<2>(e) << "\n";
        }
    }

    void simuRabbit(int gen) {
        vector<vector<Cell>> next = grid;
        
        // Vectores para almacenar propuestas
        vector<int> fromX, fromY, toX, toY, propGen;
        
        // 1) Recolectar propuestas en paralelo
        #pragma omp parallel
        {
            vector<int> local_fromX, local_fromY, local_toX, local_toY, local_propGen;
            
            #pragma omp for collapse(2) schedule(dynamic)
            for (int i=0; i<R; i++) {
                for (int j=0; j<C; j++) {
                    if (grid[i][j].type == RABBIT) {
                        auto cand = candidatesEmpty(i, j);
                        auto tgt = selectRule(cand, gen, i, j);
                        local_fromX.push_back(i);
                        local_fromY.push_back(j);
                        local_toX.push_back(tgt.first);
                        local_toY.push_back(tgt.second);
                        local_propGen.push_back(grid[i][j].genProc);
                    }
                }
            }
            
            // Combinar vectores locales en la región crítica
            #pragma omp critical
            {
                fromX.insert(fromX.end(), local_fromX.begin(), local_fromX.end());
                fromY.insert(fromY.end(), local_fromY.begin(), local_fromY.end());
                toX.insert(toX.end(), local_toX.begin(), local_toX.end());
                toY.insert(toY.end(), local_toY.begin(), local_toY.end());
                propGen.insert(propGen.end(), local_propGen.begin(), local_propGen.end());
            }
        }

        // 2) Agrupar propuestas por destino
        map<pair<int,int>, vector<int>> bucket;
        for (int i=0; i<(int)fromX.size(); i++) {
            bucket[{toX[i], toY[i]}].push_back(i);
        }

        // 3) Resolver conflictos y aplicar movimientos
        for (auto &kv : bucket) {
            int tx = kv.first.first;
            int ty = kv.first.second;
            auto &vec = kv.second;
            
            int best = vec[0];
            for (int id : vec)
                if (propGen[id] > propGen[best]) best = id;

            int fx = fromX[best], fy = fromY[best];
            bool moved = !(fx == tx && fy == ty);

            if (moved) {
                if (propGen[best] >= GEN_PROC_RABBITS) {
                    next[fx][fy] = Cell(RABBIT, 0, 0);
                    next[tx][ty] = Cell(RABBIT, 0, 0);
                } else {
                    next[fx][fy] = Cell();
                    next[tx][ty] = Cell(RABBIT, propGen[best] + 1, 0);
                }
            } else {
                next[fx][fy] = Cell(RABBIT, propGen[best] + 1, 0);
            }
        }

        // Mantener rocas
        #pragma omp parallel for collapse(2)
        for (int i=0; i<R; i++) {
            for (int j=0; j<C; j++) {
                if (grid[i][j].type == ROCK)
                    next[i][j] = Cell(ROCK);
            }
        }

        grid = next;
    }

    void simuFox(int gen) {
        vector<vector<Cell>> next = grid;
        vector<int> fx, fy, tx, ty, gp, hg;
        vector<bool> dead(R*C, false);

        // 1) Generar propuestas en paralelo
        #pragma omp parallel
        {
            vector<int> l_fx, l_fy, l_tx, l_ty, l_gp, l_hg;
            vector<int> l_dead_idx;
            
            #pragma omp for collapse(2) schedule(dynamic)
            for (int i=0; i<R; i++) {
                for (int j=0; j<C; j++) {
                    if (grid[i][j].type == FOX) {
                        int newH = grid[i][j].hunger + 1;
                        auto candRab = candidatesRabbit(i, j);
                        
                        if (!candRab.empty()) {
                            auto tgt = selectRule(candRab, gen, i, j);
                            l_fx.push_back(i); l_fy.push_back(j);
                            l_tx.push_back(tgt.first); l_ty.push_back(tgt.second);
                            l_gp.push_back(grid[i][j].genProc);
                            l_hg.push_back(0);
                        } else if (newH >= GEN_FOOD_FOXES) {
                            l_dead_idx.push_back(i*C + j);
                        } else {
                            auto candEmpty = candidatesEmpty(i, j);
                            auto tgt = selectRule(candEmpty, gen, i, j);
                            l_fx.push_back(i); l_fy.push_back(j);
                            l_tx.push_back(tgt.first); l_ty.push_back(tgt.second);
                            l_gp.push_back(grid[i][j].genProc);
                            l_hg.push_back(newH);
                        }
                    }
                }
            }
            
            #pragma omp critical
            {
                fx.insert(fx.end(), l_fx.begin(), l_fx.end());
                fy.insert(fy.end(), l_fy.begin(), l_fy.end());
                tx.insert(tx.end(), l_tx.begin(), l_tx.end());
                ty.insert(ty.end(), l_ty.begin(), l_ty.end());
                gp.insert(gp.end(), l_gp.begin(), l_gp.end());
                hg.insert(hg.end(), l_hg.begin(), l_hg.end());
                for (int idx : l_dead_idx) dead[idx] = true;
            }
        }

        // Eliminar zorros muertos de hambre
        for (int i=0; i<R*C; i++) {
            if (dead[i]) next[i/C][i%C] = Cell();
        }

        // 2) Separar en comer y mover
        map<pair<int,int>, vector<int>> eatB, movB;
        for (int i=0; i<(int)fx.size(); i++) {
            if (hg[i] == 0) eatB[{tx[i], ty[i]}].push_back(i);
            else movB[{tx[i], ty[i]}].push_back(i);
        }

        // 3) Resolver y aplicar comer
        for (auto &kv : eatB) {
            int txp = kv.first.first, typ = kv.first.second;
            auto &vec = kv.second;
            
            int best = vec[0];
            for (int id : vec)
                if (gp[id] > gp[best] || (gp[id]==gp[best] && hg[id] < hg[best]))
                    best = id;

            int ox = fx[best], oy = fy[best];
            bool moved = !(ox == txp && oy == typ);

            if (moved) {
                if (gp[best] >= GEN_PROC_FOXES) {
                    next[ox][oy] = Cell(FOX, 0, 0);
                    next[txp][typ] = Cell(FOX, 0, 0);
                } else {
                    next[ox][oy] = Cell();
                    next[txp][typ] = Cell(FOX, gp[best]+1, 0);
                }
            } else {
                next[ox][oy] = Cell(FOX, gp[best]+1, 0);
            }
        }

        // 4) Resolver y aplicar mover
        for (auto &kv : movB) {
            int txp = kv.first.first, typ = kv.first.second;
            auto &vec = kv.second;
            
            int best = vec[0];
            for (int id : vec)
                if (gp[id] > gp[best] || (gp[id]==gp[best] && hg[id] < hg[best]))
                    best = id;

            int ox = fx[best], oy = fy[best];
            bool moved = !(ox == txp && oy == typ);
            
            if (dead[ox*C + oy]) continue;

            if (moved) {
                if (gp[best] >= GEN_PROC_FOXES) {
                    next[ox][oy] = Cell(FOX,0,0);
                    next[txp][typ] = Cell(FOX,0,0);
                } else {
                    next[ox][oy] = Cell();
                    next[txp][typ] = Cell(FOX, gp[best]+1, hg[best]);
                }
            } else {
                next[ox][oy] = Cell(FOX, gp[best]+1, hg[best]);
            }
        }

        // Conservar rocas
        #pragma omp parallel for collapse(2)
        for (int i=0; i<R; i++) {
            for (int j=0; j<C; j++) {
                if (grid[i][j].type == ROCK)
                    next[i][j] = Cell(ROCK);
            }
        }

        grid = next;
    }

    void simulate(bool verbose = false) {
        if (verbose) {
            cout << "Gen 0\n";
            printGrid();
            cout << "\n";
        }
        
        for (int g=1; g<=N_GEN; g++) {
            simuRabbit(g-1);
            simuFox(g-1);
            
            if (verbose) {
                cout << "Gen " << g << "\n";
                printGrid();
                cout << "\n";
            }
        }
    }
};

int main() {
    int pr, pf, ff, ngen, R, C, N;
    cin >> pr >> pf >> ff >> ngen >> R >> C >> N;
    
    Ecosystem eco(R,C,ngen,pr,pf,ff);
    
    for(int i=0;i<N;i++){
        string obj; int x,y;
        cin>>obj>>x>>y;
        eco.placeObject(obj,x,y);
    }
    
    eco.simulate(true);
    cout<<"\n";
    eco.printFinalState();
    
    return 0;
}