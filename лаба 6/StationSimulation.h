#pragma once
#include <array>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <iostream>
#include "CommandCenter.h"
#include "StationFacade.h"
#include "ResourcePackage.h"
struct ScienceMissionRules {
 std::string name() const { return "Научная миссия"; }
 void setup(StationFacade& f, CommandCenter&) const {
  f.buildModule("research","Лаборатория 1"); f.buildModule("research","Лаборатория 2"); f.buildModule("reactor","Реактор");
  f.activateModule(ModuleRef::byIndex(0)); f.activateModule(ModuleRef::byIndex(1)); f.activateModule(ModuleRef::byIndex(2));
 }
 bool victory(int research,int,const CommandCenter&) const { return research>=3; }
 bool defeat(int,int turn,const CommandCenter&) const { return turn>12; }
 int maxActionsPerTurn() const { return 1; }
 bool same(const ScienceMissionRules&) const { return true; }
};
struct SurvivalRules {
 std::string name() const { return "Выживание"; }
 void setup(StationFacade& f,CommandCenter& c) const {
  f.buildModule("crew","Жилой отсек"); f.buildModule("reactor","Реактор");
  f.activateModule(ModuleRef::byIndex(0)); f.activateModule(ModuleRef::byIndex(1));
  c.receiveResources(ResourcePackage{0.0,0.0,1});
 }
 bool victory(int,int turn,const CommandCenter&) const { return turn>=15; }
 bool defeat(int,int,const CommandCenter& c) const { return c.getOxygen()<=0.0; }
 int maxActionsPerTurn() const { return 1; }
 bool same(const SurvivalRules&) const { return true; }
};
template<class Rules,int Players> class StationSimulation {
 static_assert(Players==1 || Players==2,"Поддерживаются 1 или 2 игрока");
 struct State { virtual ~State()=default; virtual const char* name() const=0; };
 struct Waiting:State { const char* name() const override{return "WaitingForPlayer";} };
 struct Processing:State { const char* name() const override{return "ProcessingAction";} };
 struct Over:State { const char* name() const override{return "SimulationOver";} };
public:
 static StationSimulation& getInstance(const Rules& r) {
  static StationSimulation instance(r);
  if(!instance.rules_.same(r)) throw std::logic_error("Singleton уже создан с другой конфигурацией; перезапустите процесс.");
  return instance;
 }
 StationSimulation(const StationSimulation&)=delete;
 StationSimulation& operator=(const StationSimulation&)=delete;
 void run() {
  if(started_) throw std::logic_error("Сессия уже запущена");
  started_=true; rules_.setup(facade_,center_); changeState(std::make_unique<Waiting>()); printStatus();
 }
 void submit(const std::string& command) {
  if(!started_){std::cout<<"Сначала запустите run().\n";return;}
  if(over_){std::cout<<"Симуляция завершена; действия запрещены.\n";return;}
  changeState(std::make_unique<Processing>());
  auto result=facade_.processInput(command);
  std::cout<<(result.ok?"":"ОШИБКА: ")<<result.message<<"\n";
  if(result.ok && command.rfind("research",0)==0) ++researchActions_;
  if constexpr(Players==2) if(result.ok) ++scores_[currentPlayer_];
  if(rules_.victory(researchActions_,turn_,center_)){finish("ПОБЕДА");return;}
  if(rules_.defeat(researchActions_,turn_,center_)){finish("ПОРАЖЕНИЕ");return;}
  nextTurn();
  if constexpr(std::is_same_v<Rules,SurvivalRules>) {
   center_.receiveResources(ResourcePackage{0.0,-8.0,0});
   if(turn_%3==0) facade_.triggerEvent("storm");
   if(rules_.defeat(researchActions_,turn_,center_)){finish("ПОРАЖЕНИЕ: кислород исчерпан");return;}
  }
  changeState(std::make_unique<Waiting>()); printStatus();
 }
private:
 explicit StationSimulation(const Rules& r):rules_(r),center_(1500.0,500.0,5,8),facade_(center_){}
 void changeState(std::unique_ptr<State> s){state_=std::move(s);std::cout<<"[State] "<<state_->name()<<"\n";}
 void nextTurn(){currentPlayer_=(currentPlayer_+1)%Players;if(currentPlayer_==0)++turn_;}
 void finish(const std::string& m){over_=true;changeState(std::make_unique<Over>());std::cout<<m<<"; ходов: "<<turn_<<"\n";for(int i=0;i<Players;++i)std::cout<<"Игрок "<<i+1<<": "<<scores_[i]<<" очков\n";}
 void printStatus(){std::cout<<"\n["<<rules_.name()<<"] ход "<<turn_+1<<", игрок "<<currentPlayer_+1<<"/"<<Players<<"\n";auto r=facade_.getStatus();std::cout<<r.message<<"\nКоманды: help, status, build, activate, research, repair, tick. end — выход.\n";}
 Rules rules_; CommandCenter center_; StationFacade facade_; std::unique_ptr<State> state_;
 std::array<int,Players> scores_{}; int currentPlayer_=0,turn_=0,researchActions_=0; bool started_=false,over_=false;
};
