#include "FlightLog.h"
#include "AccObject.h"
#include "PlayStats.h"
#include <algorithm>
#include <cmath>
#include <sstream>

using std::string;
using std::to_string;
using E = Expedition;

FlightCode FlightCode::current(unsigned map)
{
	FlightCode c;
	c.seed = map;
	c.mode = GameSettings::gameMode();
	c.difficulty = GameSettings::difficulty();
	c.daily = GameSettings::daily();
	return c;
}

string FlightCode::str() const
{
	string body = "L"+to_string(mode+1)+to_string(difficulty+1)+(daily ? "1-" : "0-")+to_string(seed);
	unsigned check = 0;
	for(char c : body) check = (check*31+c)%97;
	return body+"-"+(check < 10 ? "0" : "")+to_string(check);
}

bool FlightCode::parse(const string &s)
{
	if(s.size() < 9 || s.size() > 18 || s[0] != 'L' || s[4] != '-' || s[s.size()-3] != '-') return false;
	FlightCode c;
	c.mode = s[1]-'1';
	c.difficulty = s[2]-'1';
	c.daily = s[3]=='1';
	if(c.mode < 0 || c.mode >= MODE_COUNT || c.difficulty < 0 || c.difficulty >= DIF_QTD) return false;
	for(size_t i = 5; i < s.size()-3; ++i)
	{
		if(s[i] < '0' || s[i] > '9') return false;
		c.seed = c.seed*10+(s[i]-'0');
	}
	if(!c.seed || c.str() != s) return false;
	*this = c;
	return true;
}

bool FlightCode::apply() const
{
	if(!seed || (daily && to_string(seed) != PlayStats::todayKey())) return false;
	GameSettings::gameMode() = mode;
	GameSettings::difficulty() = difficulty;
	GameSettings::daily() = daily;
	GameSettings::seed() = daily ? 0 : seed;
	return true;
}

namespace
{
string goalCode;
int goalValue = 0;
}

void FlightCode::setGoal(int value) const
{
	goalCode = str();
	goalValue = value;
}

int FlightCode::goal() const
{
	return goalValue > 0 && goalCode == str() ? goalValue : 0;
}

string FlightCode::goalLabel() const
{
	if(!goal()) return "";
	return mode == MODE_TRAV ? "Bata o tempo de "+to_string(goal()/1000)+","+
	       to_string(1000+goal()%1000).substr(1)+" s" : "Supere "+to_string(goal())+" pontos";
}

const char *FlightCode::rule(int n)
{
	static const char *rules[] = {"Voo livre de modificadores", "Propulsores • motor 15% mais forte",
		"Retorno rápido • impulso recarrega 0,7 s antes", "Frenesi • intervalo entre tiros 25% menor"};
	return rules[n];
}

// Semana com início na segunda-feira à meia-noite em Brasília.
int FlightLog::weekKey(time_t now)
{
	return int((now-3*3600+3*86400)/(7*86400));
}

const char *FlightLog::goal(int w)
{
	static const char *goals[] = {"Derrube 5 UFOs","Use 25 impulsos","Vença 3 partidas"};
	return goals[w%3];
}

int FlightLog::target(int w)
{
	return w%3 == 0 ? 5 : w%3 == 1 ? 25 : 3;
}

void FlightLog::finish(const FlightRecord &r, int weekStarted)
{
	if(flights < 1000000000) ++flights;
	if(r.won && wins < flights) ++wins;
	aliens |= r.foes;
	for(int i = 0; i < E::TECH_COUNT; ++i)
		if(r.levels[i]) known |= 1<<i;
	recent.insert(recent.begin(),r);
	if(recent.size() > 10) recent.pop_back();
	if(r.sector && std::any_of(r.levels.begin(),r.levels.end(),[](int n){ return n > 0; }))
	{
		for(int i = 0; i < E::EVOLUTION_COUNT; ++i)
			if(r.levels[E::recipes[i].a] == 3 && r.levels[E::recipes[i].b] == 3) evolutions |= 1<<i;
		// Guarde a melhor marca de cada configuração.
		auto it = std::find_if(builds.begin(),builds.end(),[&](const FlightRecord &b) {
			return b.hull == r.hull && b.levels == r.levels;
		});
		if(it == builds.end()) builds.push_back(r);
		else if(r.points > it->points) *it = r;
		std::stable_sort(builds.begin(),builds.end(),[](const FlightRecord &a,const FlightRecord &b) {
			return a.points > b.points;
		});
		if(builds.size() > 5) builds.pop_back();
	}
	bonus = 0;
	if(weekStarted > week) { week = weekStarted; progress = 0; }
	if(week != weekStarted || progress >= target(week)) return;
	int step = week%3 == 0 ? r.ufos : week%3 == 1 ? r.dashes : int(r.won);
	progress = (std::min)(target(week),progress+step);
	if(progress == target(week)) bonus = 8;
}

void Ghost::sample(int ms, float x, float y, float angle, bool finish)
{
	if(!path.empty() && !finish && ms-path.back().ms < interval) return;
	if(!path.empty() && path.back().ms == ms) path.pop_back();
	if(path.size() >= 1024)
	{
		for(size_t i = 0; i < 512; ++i) path[i] = path[i*2];
		path.resize(512);
		interval *= 2;
	}
	path.push_back({ms,int(roundf(x)),int(roundf(y)),int(roundf(angle))});
}

bool Ghost::position(int ms, float &x, float &y, float &angle) const
{
	if(path.size() < 2 || ms < 0 || ms > path.back().ms) return false;
	auto b = std::lower_bound(path.begin()+1,path.end(),ms,[](const Point &p,int t){ return p.ms < t; });
	const auto &a = *(b-1);
	float t = float(ms-a.ms)/(b->ms-a.ms);
	x = a.x+t*(b->x-a.x);
	y = a.y+t*(b->y-a.y);
	angle = a.angle+t*remainderf(float(b->angle-a.angle),360);
	return true;
}

void Ghost::render(int ms, float cx, float cy) const
{
	float x,y,angle;
	if(!position(ms,x,y,angle)) return;
	x -= cx;
	y -= cy;
	float c = cosf(angle*PI/180), s = sinf(angle*PI/180);
	const int outline[][2] = {{0,-39},{10,-6},{31,25},{10,19},{0,30},{-10,19},{-31,25},{-10,-6},{0,-39}};
	for(int i = 0; i < 8; ++i)
	{
		auto p = outline[i], q = outline[i+1];
		SDLBase::drawLine(x+c*p[0]+s*p[1],y-s*p[0]+c*p[1],x+c*q[0]+s*q[1],y-s*q[0]+c*q[1],0x92FFE2,3);
	}
}

const Ghost *FlightLog::findGhost(const string &code) const
{
	for(const auto &g : ghosts) if(g.code == code) return &g;
	return nullptr;
}

void FlightLog::write(FILE *f) const
{
	fprintf(f,"log stats %d %d %d %d %d %d %d %d\n",flights,wins,known,aliens,evolutions,week,progress,int(showGhost));
	auto save = [f](const char *kind,const FlightRecord &r){
		fprintf(f,"log %s %s %d %d %d %d %d %d %d %d %d %d %d %d ",kind,r.code.str().c_str(),
		        r.points,r.ms,r.sector,r.hull,r.combo,r.kills,r.ufos,r.shots,r.dashes,r.damage,r.captures,int(r.won));
		for(int n : r.levels) fputc('0'+n,f);
		fputc('\n',f);
	};
	for(const auto &r : recent) save("run",r);
	for(const auto &r : builds) save("build",r);
	for(const auto &g : ghosts)
	{
		fprintf(f,"log ghost %s\n",g.code.c_str());
		for(auto &p : g.path) fprintf(f,"log p %d %d %d %d\n",p.ms,p.x,p.y,p.angle);
	}
}

void FlightLog::readLine(const char *line)
{
	std::istringstream in(line);
	string tag,code;
	in >> tag;
	if(tag == "stats")
	{
		int visible;
		if(in >> flights >> wins >> known >> aliens >> evolutions >> week >> progress >> visible)
			showGhost = visible != 0;
	}
	else if(tag == "run" || tag == "build")
	{
		auto &list = tag == "run" ? recent : builds;
		if(list.size() >= (tag == "run" ? 10u : 5u)) return;
		FlightRecord r;
		string levels;
		if(!(in >> code >> r.points >> r.ms >> r.sector >> r.hull >> r.combo >> r.kills >> r.ufos
		   >> r.shots >> r.dashes >> r.damage >> r.captures >> r.won >> levels)) return;
		if(!r.code.parse(code) || r.ms < 0 || r.points < 0 || r.sector < 0 || r.sector > E::LAST ||
		   r.hull < 0 || r.hull > 2 || levels.size() != E::TECH_COUNT || levels.find_first_not_of("0123") != string::npos) return;
		for(int i = 0; i < E::TECH_COUNT; ++i) r.levels[i] = levels[i]-'0';
		list.push_back(r);
	}
	else if(tag == "ghost")
	{
		if(ghosts.size() < 8) { ghosts.emplace_back(); in >> ghosts.back().code; }
	}
	else if(tag == "p" && !ghosts.empty())
	{
		auto &path = ghosts.back().path;
		Ghost::Point p;
		if(path.size() < 1024 && (in >> p.ms >> p.x >> p.y >> p.angle) &&
		   (path.empty() ? p.ms == 0 : p.ms > path.back().ms) &&
		   p.x >= 0 && p.x <= 32767 && p.y >= 0 && p.y <= 32767 && p.angle >= -360 && p.angle <= 360)
			path.push_back(p);
	}
}

void FlightLog::validate()
{
	if(flights < 0 || flights > 1000000000) flights = 0;
	if(wins < 0 || wins > flights) wins = 0;
	if(week < 0 || week > weekKey() || progress < 0 || progress > target(week)) week = progress = 0;
	ghosts.erase(std::remove_if(ghosts.begin(),ghosts.end(),[](const Ghost &g){
		FlightCode c;
		return !c.parse(g.code) || c.mode != MODE_TRAV || g.path.size() < 2;
	}),ghosts.end());
}
