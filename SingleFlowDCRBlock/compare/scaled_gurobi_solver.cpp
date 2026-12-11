// Physical Gurobi adapter for the same scaled DCR model as compare.cpp.
// Models survive objective/arc-closure updates between Lagrangian calls.
#include "CDASolver.h"
#include "MultiFlowDCRBlock.h"
#include "scaled_dcr_model.h"
#include "scaled_dcr_certificate.h"
#include "../dcr_primal_validation.h"
#include <atomic>
#include <fstream>
#include <memory>
#include <iomanip>

namespace SMSpp_di_unipi_it {
class ScaledGurobiDCRSolver : public CDASolver {
 public:
 enum { strParameters = strLastParCDAS };
 enum { intCertificateMaxNodes = intLastParCDAS };
 enum { dblCertificateMaxTime = dblLastParCDAS };
 void set_Block(Block *b) override {if(b!=f_Block){model.reset();certificate.clear();signature.clear();}CDASolver::set_Block(b);}
 void set_par(idx_type p,int v) override {
  if(p==intMaxThread){if(v!=1)throw std::invalid_argument("scaled Gurobi DCR needs one thread");}
  else if(p==intLogVerb)verbosity=v;
  else if(p==intCertificateMaxNodes){if(v<0)throw std::invalid_argument("negative certificate node limit");certificate_nodes=v;}
  else CDASolver::set_par(p,v);
 }
 int get_int_par(idx_type p)const override {if(p==intMaxThread)return 1;if(p==intLogVerb)return verbosity;if(p==intCertificateMaxNodes)return certificate_nodes;return CDASolver::get_int_par(p);}
 int get_dflt_int_par(idx_type p)const override {if(p==intMaxThread || p==intLogVerb)return 1;if(p==intCertificateMaxNodes)return 128;return CDASolver::get_dflt_int_par(p);}
 idx_type get_num_int_par()const override{return intCertificateMaxNodes+1;}
 idx_type int_par_str2idx(const std::string&s)const override{return s=="intCertificateMaxNodes"?intCertificateMaxNodes:CDASolver::int_par_str2idx(s);}
 const std::string&int_par_idx2str(idx_type p)const override{static const std::string name="intCertificateMaxNodes";return p==intCertificateMaxNodes?name:CDASolver::int_par_idx2str(p);}
 void set_par(idx_type p,double v) override {if(p==dblMaxTime)budget=v;else if(p==dblRelAcc)relative=v;else if(p==dblAbsAcc)absolute=v;else if(p==dblCertificateMaxTime){if(v<0||std::isnan(v))throw std::invalid_argument("invalid certificate time limit");certificate_time=v;}else CDASolver::set_par(p,v);}
 double get_dbl_par(idx_type p)const override {if(p==dblMaxTime)return budget;if(p==dblRelAcc)return relative;if(p==dblAbsAcc)return absolute;if(p==dblCertificateMaxTime)return certificate_time;return CDASolver::get_dbl_par(p);}
 double get_dflt_dbl_par(idx_type p)const override{return p==dblCertificateMaxTime?1.:CDASolver::get_dflt_dbl_par(p);}
 idx_type get_num_dbl_par()const override{return dblCertificateMaxTime+1;}
 idx_type dbl_par_str2idx(const std::string&s)const override{return s=="dblCertificateMaxTime"?dblCertificateMaxTime:CDASolver::dbl_par_str2idx(s);}
 const std::string&dbl_par_idx2str(idx_type p)const override{static const std::string name="dblCertificateMaxTime";return p==dblCertificateMaxTime?name:CDASolver::dbl_par_idx2str(p);}
 void set_par(idx_type p,std::string &&v)override {if(p==strParameters)parameters=std::move(v);else CDASolver::set_par(p,std::move(v));}
 const std::string &get_str_par(idx_type p)const override {if(p==strParameters)return parameters;return CDASolver::get_str_par(p);}
 const std::string &get_dflt_str_par(idx_type p)const override {static const std::string file="NativeGurobi.prm";return p==strParameters?file:CDASolver::get_dflt_str_par(p);}
 idx_type get_num_str_par()const override{return strParameters+1;}
 idx_type str_par_str2idx(const std::string &s)const override {if(s=="strGurobiParameters")return strParameters;return CDASolver::str_par_str2idx(s);}
 const std::string &str_par_idx2str(idx_type p)const override {static const std::string name="strGurobiParameters";return p==strParameters?name:CDASolver::str_par_idx2str(p);}
 bool has_var_solution()override{return feasible;}
 bool is_var_feasible()override{return feasible;}
 bool has_dual_solution()override{return false;}
 void get_dual_solution(Configuration * = nullptr)override {throw std::logic_error("DCR mixed-integer model has no dual solution");}
 OFValue get_lb()override{return lower;}
 OFValue get_ub()override{return upper;}
 OFValue get_var_value()override{return upper;}
 double get_elapsed_time()const override{return elapsed;}
 void get_var_solution(Configuration * = nullptr)override {
  if(!feasible)throw std::logic_error("no verified Gurobi DCR incumbent");
  for(std::size_t k=0;k<flows.size();++k){flows[k]->set_x(xs[k].begin());flows[k]->set_r(rs[k].begin());}
 }
 Solution *get_Solution(Configuration *c=nullptr)override {get_var_solution();return f_Block->get_Solution(c,false);}
 int compute(bool =true)override {
  lock();const auto started=DCRScaled::Clock::now();
  struct Release {ScaledGurobiDCRSolver &s;DCRScaled::Clock::time_point start;~Release(){s.elapsed=DCRScaled::seconds(start);s.unlock();}} release{*this,started};
  lower=-Inf<double>();upper=Inf<double>();feasible=false;mod_clear();flows.clear();
  if(auto one=dynamic_cast<SingleFlowDCRBlock *>(f_Block))flows.push_back(one);
  else if(auto multi=dynamic_cast<MultiFlowDCRBlock *>(f_Block))for(auto child:multi->get_nested_Blocks()){auto flow=dynamic_cast<SingleFlowDCRBlock *>(child);if(!flow)throw std::invalid_argument("expected DCR commodity");flows.push_back(flow);}
  else throw std::invalid_argument("scaled Gurobi needs a physical DCR block");
  if(flows.empty())throw std::invalid_argument("DCR has no commodities");
  for(auto flow:flows)flow->generate_objective();
  std::vector<double> key{double(flows.size())};
  for(auto b:flows){key.insert(key.end(),{double(b->get_NNodes()),double(b->get_NArcs()),b->get_MTU(),b->get_rho(),b->get_FlowBurst(),b->get_FlowDeadline()});for(unsigned a=0;a<b->get_NArcs();++a)key.insert(key.end(),{double(b->get_SN(a)),double(b->get_EN(a)),b->get_U(a)});for(unsigned n=0;n<b->get_NNodes();++n)key.push_back(b->get_B(n));key.push_back(b->get_NodeDelays().size());key.insert(key.end(),b->get_NodeDelays().begin(),b->get_NodeDelays().end());key.push_back(b->get_LinkDelays().size());key.insert(key.end(),b->get_LinkDelays().begin(),b->get_LinkDelays().end());}
  auto multi=dynamic_cast<MultiFlowDCRBlock *>(f_Block);
  if(multi)key.insert(key.end(),multi->get_U().begin(),multi->get_U().end());
  if(!model || key!=signature){
   certificate.clear();
   model=std::make_unique<DCRScaled::Gurobi>();DCRScaled::new_model(*model);offsets.clear();int offset=0;
   for(auto b:flows){offsets.push_back(offset);offset+=DCRScaled::append_flow(*model,*b,offset);}
   if(multi)for(unsigned a=0;a<multi->get_NArcs();++a){std::vector<int> idx;std::vector<double> coef;for(std::size_t k=0;k<flows.size();++k){idx.push_back(offsets[k]+flows[k]->get_NArcs()+a);coef.push_back(1.0);}DCRScaled::grb(GRBaddconstr(model->model,idx.size(),idx.data(),coef.data(),GRB_LESS_EQUAL,multi->get_U()[a]/DCRScaled::rate_scale,nullptr));}
   DCRScaled::grb(GRBupdatemodel(model->model));signature=std::move(key);
  }
  auto m=model->model;auto env=GRBgetenv(m);
  DCRScaled::grb(GRBresetparams(env));
  DCRScaled::grb(GRBreadparams(env,parameters.c_str()));
  DCRScaled::grb(GRBsetintparam(env,"MIQCPMethod",0));
  DCRScaled::grb(GRBsetintparam(env,"PreMIQCPForm",1));
  DCRScaled::grb(GRBsetintparam(env,"BarHomogeneous",1));
  DCRScaled::grb(GRBsetintparam(env,"Threads",1));DCRScaled::grb(GRBsetintparam(env,"LogToConsole",0));DCRScaled::grb(GRBsetintparam(env,"OutputFlag",1));
  const std::string prefix="gurobi-model-"+std::to_string(id);
  DCRScaled::grb(GRBsetstrparam(env,"LogFile",(prefix+".log").c_str()));
  // Multipliers can dwarf the original costs. Normalize the current
  // objective too, retaining original-unit bounds and absolute accuracy.
  double divisor=DCRScaled::objective_scale;
  for(auto b:flows)for(unsigned a=0;a<b->get_NArcs();++a)if(!b->is_deleted(a) && !b->is_closed(a))divisor=std::max({divisor,std::abs(b->get_x_obj_coeff(a)),std::abs(b->get_C(a))*DCRScaled::rate_scale});
  DCRScaled::grb(GRBsetdblparam(env,"MIPGap",relative));DCRScaled::grb(GRBsetdblparam(env,"MIPGapAbs",absolute/divisor));
  for(std::size_t k=0;k<flows.size();++k){auto b=flows[k];int o=offsets[k],na=b->get_NArcs();for(int a=0;a<na;++a){bool closed=b->is_closed(a)||b->is_deleted(a);DCRScaled::grb(GRBsetdblattrelement(m,"Obj",o+a,closed?0:b->get_x_obj_coeff(a)/divisor));DCRScaled::grb(GRBsetdblattrelement(m,"Obj",o+na+a,closed?0:b->get_C(a)*DCRScaled::rate_scale/divisor));DCRScaled::grb(GRBsetdblattrelement(m,"UB",o+a,closed?0:1));DCRScaled::grb(GRBsetdblattrelement(m,"UB",o+na+a,closed?0:b->get_U(a)/DCRScaled::rate_scale));}}
  DCRScaled::grb(GRBupdatemodel(m));
  int result=kError;bool disable_dual_reductions=false;double native_lower=-Inf<double>();
  for(int attempt=0;attempt<4;++attempt){
   double left=budget-DCRScaled::seconds(started);if(left<=0)return kStopTime;
   DCRScaled::grb(GRBsetdblparam(env,"TimeLimit",std::isfinite(left)?left:GRB_INFINITY));
   if(attempt){
    // A reset can retain problematic MIQCP presolve state after objective
    // updates. Copy only the mathematical model into a clean environment.
    GRBmodel *fresh=nullptr;auto &shared=DCRScaled::shared_environment();
    {std::lock_guard<std::mutex> hold(shared.mutex);DCRScaled::grb(GRBcopymodeltoenv(m,shared.env,&fresh));}
    GRBfreemodel(m);model->model=m=fresh;env=GRBgetenv(m);
    DCRScaled::grb(GRBreadparams(env,parameters.c_str()));
    DCRScaled::grb(GRBsetintparam(env,"Threads",1));
    DCRScaled::grb(GRBsetintparam(env,"LogToConsole",0));
    DCRScaled::grb(GRBsetintparam(env,"OutputFlag",1));
    DCRScaled::grb(GRBsetstrparam(env,"LogFile",(prefix+".log").c_str()));
    DCRScaled::grb(GRBsetintparam(env,"MIQCPMethod",0));
    DCRScaled::grb(GRBsetintparam(env,"PreMIQCPForm",1));
    DCRScaled::grb(GRBsetintparam(env,"BarHomogeneous",1));
    DCRScaled::grb(GRBsetdblparam(env,"MIPGap",relative));
    DCRScaled::grb(GRBsetdblparam(env,"MIPGapAbs",absolute/divisor));
    DCRScaled::grb(GRBsetdblparam(env,"TimeLimit",left));
    // Excessively tight barrier termination can itself cause numerical
    // failure. These alternatives keep the SAME primal/gap acceptance tests.
    if(attempt==2)DCRScaled::grb(GRBsetdblparam(env,"BarQCPConvTol",1e-9));
    DCRScaled::grb(GRBsetintparam(env,"NumericFocus",3));
    if(attempt==3){
     DCRScaled::grb(GRBsetintparam(env,"MIQCPMethod",1));
     DCRScaled::grb(GRBsetintparam(env,"ScaleFlag",0));
     DCRScaled::grb(GRBsetintparam(env,"Aggregate",0));
    }
   }
   if(disable_dual_reductions)DCRScaled::grb(GRBsetintparam(env,"DualReductions",0));
   DCRScaled::grb(GRBwriteparams(env,(prefix+".prm").c_str()));DCRScaled::grb(GRBoptimize(m));
   int status,count;DCRScaled::grb(GRBgetintattr(m,"Status",&status));DCRScaled::grb(GRBgetintattr(m,"SolCount",&count));
   if(status==GRB_INFEASIBLE){lower=upper=Inf<double>();return kInfeasible;}
   const bool certified=status==GRB_OPTIMAL || status==GRB_TIME_LIMIT || status==GRB_NODE_LIMIT || status==GRB_ITERATION_LIMIT;
   if(status==GRB_INF_OR_UNBD)disable_dual_reductions=true;
   if(!certified)continue;
   DCRScaled::grb(GRBgetdblattr(m,"ObjBound",&native_lower));native_lower=std::abs(native_lower)>=GRB_INFINITY/2?-Inf<double>():native_lower*divisor;
   xs.resize(flows.size());rs.resize(flows.size());bool valid=count>0;double cost=0;
   if(valid)for(std::size_t k=0;k<flows.size();++k){auto b=flows[k];int n=b->get_NArcs();xs[k].resize(n);rs[k].resize(n);DCRScaled::grb(GRBgetdblattrarray(m,"X",offsets[k],n,xs[k].data()));DCRScaled::grb(GRBgetdblattrarray(m,"X",offsets[k]+n,n,rs[k].data()));for(auto &r:rs[k])r*=DCRScaled::rate_scale;auto c=DCRScaled::check(*b,xs[k],rs[k]);valid &= c.feasible && DCRScaled::check(*b,xs[k],rs[k],true).feasible;cost+=c.cost;}
   if(valid && multi)for(unsigned a=0;a<multi->get_NArcs();++a){long double rate=0;for(auto &r:rs)rate+=r[a];if(rate>multi->get_U()[a]+1e-8*std::max(1.0,std::abs(multi->get_U()[a])))valid=false;}
   if(valid){
    DCRPrimal::Point point{xs,rs};
    valid=DCRPrimal::polish(flows,multi?&multi->get_U():nullptr,point);
    if(valid){xs=std::move(point.x);rs=std::move(point.r);DCRPrimal::Point checked{xs,rs};cost=std::nextafter(double(DCRPrimal::cost(flows,checked)),INFINITY);}
   }
   if(valid && native_lower>cost+std::max(1e-6,1e-8*std::max(1.0,std::abs(cost))))valid=false;
   if(valid){
    const bool accurate=cost-native_lower<=std::max(absolute,relative*std::max(1.0,std::abs(cost)));
    if(status==GRB_OPTIMAL && !accurate && attempt<3)continue;
    feasible=true;upper=cost;result=status==GRB_OPTIMAL?(accurate?kOK:kLowPrecision):kStopTime;break;
   }
   if(!count && status!=GRB_OPTIMAL){result=kStopTime;break;}
   native_lower=-Inf<double>();
  }
  if(result==kError){
   // Keep the exact failing objective/closures for numerical diagnosis.
   DCRScaled::grb(GRBwrite(m,(prefix+"-failed.mps").c_str()));
   lower=-Inf<double>();upper=Inf<double>();feasible=false;
  }
  double certificate_seconds=0;
  if(result!=kError){
   const auto before=DCRScaled::Clock::now();
   const double limit=certificate_time==0?INFINITY:certificate_time;
   lower=certificate.bound(m,flows,offsets,divisor,std::max(0.,std::min(limit,budget-DCRScaled::seconds(started))),upper,std::max(absolute,relative*std::max(1.,std::abs(upper))),certificate_nodes);
   certificate_seconds=DCRScaled::seconds(before);
   if(feasible && lower>upper)throw std::logic_error("checked lower bound contradicts strict incumbent");
   if(result==kOK && upper-lower>std::max(absolute,relative*std::max(1.,std::abs(upper))))result=kLowPrecision;
  }
  std::ofstream stats(prefix+"-calls.jsonl",std::ios::app);stats<<std::setprecision(17)<<"{\"seconds\":"<<DCRScaled::seconds(started)<<",\"objective_divisor\":"<<divisor<<",\"status\":"<<result<<",\"certificate_seconds\":"<<certificate_seconds<<",\"checked_lower\":";
  if(std::isfinite(lower))stats<<lower;else stats<<"null";
  stats<<",\"native_lower\":";if(std::isfinite(native_lower))stats<<native_lower;else stats<<"null";
  stats<<",\"verified_primal\":"<<(feasible?"true":"false")<<"}\n";
  return result;
 }
 private:
 static std::atomic<unsigned> next_id;
 unsigned id=++next_id;
 std::unique_ptr<DCRScaled::Gurobi> model;
 DCRScaled::Certificate certificate;
 std::vector<SingleFlowDCRBlock *> flows;
 std::vector<int> offsets;
 std::vector<double> signature;
 std::vector<std::vector<double>> xs,rs;
 std::string parameters="NativeGurobi.prm";
 double budget=Inf<double>(),relative=1e-6,absolute=1e-6,elapsed=0;
 double lower=-Inf<double>(),upper=Inf<double>();
 int verbosity=1;
 int certificate_nodes=128;
 double certificate_time=1;
 bool feasible=false;
 SMSpp_insert_in_factory_h;
};
std::atomic<unsigned> ScaledGurobiDCRSolver::next_id{0};
SMSpp_insert_in_factory_cpp_0(ScaledGurobiDCRSolver);
}
