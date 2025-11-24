#include <bits/stdc++.h>
using namespace std;

enum Type { EMPTY, ROCK, RABBIT, FOX };

class Cell {
public:
    Type type;
    int genProc;
    int hunger; 

    Cell(Type t=EMPTY, int p=0, int h=0) {
        type = t;
        genProc = p;
        hunger = h;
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
            : R(r), C(c), N_GEN(ngen),
            GEN_PROC_RABBITS(pr), GEN_PROC_FOXES(pf), GEN_FOOD_FOXES(ff)
        {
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
                    char ch=' ';
                    if(grid[i][j].type==ROCK) ch='*';
                    else if(grid[i][j].type==RABBIT) ch='R';
                    else if(grid[i][j].type==FOX) ch='F';
                    cout<<ch;
                }
                cout<<"\n";
            }
        }

        vector<pair<int,int>> candidatesEmpty(int x,int y){
            vector<pair<int,int>> v;
            for(int k=0;k<4;k++){
                int nx=x+dx[k], ny=y+dy[k];
                if(nx>=0 && nx<R && ny>=0 && ny<C){
                    if(grid[nx][ny].type==EMPTY)
                        v.push_back({nx,ny});
                }
            }
            return v;
        }

        vector<pair<int,int>> candidatesRabbit(int x,int y){
            vector<pair<int,int>> v;
            for(int k=0;k<4;k++){
                int nx=x+dx[k], ny=y+dy[k];
                if(nx>=0 && nx<R && ny>=0 && ny<C){
                    if(grid[nx][ny].type==RABBIT)
                        v.push_back({nx,ny});
                }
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
                    if(grid[i][j].type == ROCK)
                        out.push_back({"ROCK", i, j});
                    else if(grid[i][j].type == RABBIT)
                        out.push_back({"RABBIT", i, j});
                    else if(grid[i][j].type == FOX)
                        out.push_back({"FOX", i, j});
                }
            }

            int N = out.size();

            // EXACT output format required by assignment:
            cout << GEN_PROC_RABBITS << " "
                << GEN_PROC_FOXES   << " "
                << GEN_FOOD_FOXES   << " "
                << 0 << " "          // ← MUST print 0 (example does this)
                << R << " " << C << " "
                << N << "\n";

            // Print objects sorted by coordinates (optional but clean)
            sort(out.begin(), out.end(),
                [](auto &a, auto &b){
                    if(get<1>(a) != get<1>(b))
                        return get<1>(a) < get<1>(b);
                    return get<2>(a) < get<2>(b);
                });

            for(auto &e : out){
                cout << get<0>(e) << " "
                    << get<1>(e) << " "
                    << get<2>(e) << "\n";
            }
        }

        void simuRabbit(int gen) {
            vector<vector<Cell>> next = grid;

            // Propuestas (sin structs)
            vector<int> fromX, fromY, toX, toY, propGen;

            // 1) Recolectar propuestas
            for (int i=0; i<R; i++) {
                for (int j=0; j<C; j++) {
                    if (grid[i][j].type == RABBIT) {

                        auto cand = candidatesEmpty(i, j);
                        auto tgt  = selectRule(cand, gen, i, j);

                        fromX.push_back(i);
                        fromY.push_back(j);
                        toX.push_back(tgt.first);
                        toY.push_back(tgt.second);
                        propGen.push_back(grid[i][j].genProc);
                    }
                }
            }

            // 2) Borrar conejos del "next"
            for (int i=0;i<R;i++)
                for (int j=0;j<C;j++)
                    if (next[i][j].type == RABBIT)
                        next[i][j] = Cell();

            // 3) Resolver conflictos
            map<pair<int,int>, vector<int>> bucket;
            for (int i=0;i<fromX.size();i++)
                bucket[{toX[i], toY[i]}].push_back(i);

            // 4) Aplicar movimientos
            for (auto &kv : bucket) {

                int tx = kv.first.first;
                int ty = kv.first.second;
                auto &vec = kv.second;

                // seleccionar conejo ganador (mayor genProc)
                int best = vec[0];
                for (int id : vec)
                    if (propGen[id] > propGen[best])
                        best = id;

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
            for (int i=0;i<R;i++)
                for (int j=0;j<C;j++)
                    if (grid[i][j].type == ROCK)
                        next[i][j] = grid[i][j];

            grid = next;
        }

        void simuFox(int gen) {
            vector<vector<Cell>> next = grid;

            vector<int> fx, fy, tx, ty, gp, hg;
            vector<bool> dead(R*C, false);

            // 1) Generar propuestas
            for (int i=0;i<R;i++) {
                for (int j=0;j<C;j++) {
                    if (grid[i][j].type == FOX) {

                        auto candRabbit = candidatesRabbit(i, j);
                        if (!candRabbit.empty()) {
                            auto tgt = selectRule(candRabbit, gen, i, j);
                            fx.push_back(i); fy.push_back(j);
                            tx.push_back(tgt.first); ty.push_back(tgt.second);
                            gp.push_back(grid[i][j].genProc);
                            hg.push_back(0);
                            continue;
                        }

                        int newH = grid[i][j].hunger + 1;
                        if (newH >= GEN_FOOD_FOXES) {
                            dead[i*C + j] = true;
                            continue;
                        }

                        auto candEmpty = candidatesEmpty(i, j);
                        auto tgt = selectRule(candEmpty, gen, i, j);

                        fx.push_back(i); fy.push_back(j);
                        tx.push_back(tgt.first); ty.push_back(tgt.second);
                        gp.push_back(grid[i][j].genProc);
                        hg.push_back(newH);
                    }
                }
            }

            // eliminar zorros que murieron de hambre
            for (int i=0;i<R;i++)
                for (int j=0;j<C;j++)
                    if (dead[i*C+j])
                        next[i][j] = Cell();

            // 2) Separar propuestas: comer vs mover
            map<pair<int,int>, vector<int>> eatB, movB;

            for (int i=0;i<fx.size();i++) {
                if (grid[tx[i]][ty[i]].type == RABBIT)
                    eatB[{tx[i],ty[i]}].push_back(i);
                else
                    movB[{tx[i],ty[i]}].push_back(i);
            }

            // 3) Resolver y aplicar comer
            for (auto &kv : eatB) {
                int txp = kv.first.first;
                int typ = kv.first.second;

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
                int txp = kv.first.first;
                int typ = kv.first.second;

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

            // conservar rocas
            for (int i=0;i<R;i++)
                for (int j=0;j<C;j++)
                    if (grid[i][j].type == ROCK)
                        next[i][j] = grid[i][j];

            grid = next;
        }


        void simulate(int printEach = false) {
            for (int gen = 0; gen < N_GEN; gen++) {

                simuRabbit(gen);
                simuFox(gen);

                
            }
        }

};

int main(){
    int pr, pf, ff, ngen, R, C, N;
    cin >> pr >> pf >> ff >> ngen >> R >> C >> N;

    Ecosystem eco(R,C,ngen,pr,pf,ff);

    for(int i=0;i<N;i++){
        string obj;
        int x,y;
        cin>>obj>>x>>y;
        eco.placeObject(obj,x,y);
    }

    eco.simulate(true);
    cout<<"\n";
    eco.printFinalState();


    return 0;
}
