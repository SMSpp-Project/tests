/*--------------------------------------------------------------------------*/
/*-------------------------- File test.cpp ---------------------------------*/
/*--------------------------------------------------------------------------*/
/** @file
 * Tester of the Solver of a MasterProblemBlock on synthetic master problems
 * of a bundle method.
 *
 * The master problem has n variables and K hard components, each a
 * PolyhedralFunctionBlock whose rows are cuts F_k( x ) >= b + g x and, with
 * -V, vertical rows b + g x <= 0, and it can have a lower bound on each
 * component (-L), a box on the variables (-x) and a linear part (-b), and a
 * global lower bound (-g); it is the primal master problem, or the dual one
 * with -d. Its stabilization is that of -s, numbered as intMPStbl of
 * BundleSolver: 0 the proximal term || d ||^2 / 2 t, 1 the level, i.e., the
 * projection min || d ||^2 / 2 on the level set of the model, 2 both of
 * them (the doubly stabilized master), 3 none (the linear cutting-plane
 * master), 4 the trust region || d ||_inf <= t (a linear master); -l 1 is
 * the same as -s 2. With none the master can be unbounded, hence it is only
 * taken when the data bound it: with the box on all the variables (-x 2),
 * with the global lower bound (-g 1), or with the lower bounds on the
 * components (-L 1) and no linear part. A Solver may want the box all the
 * same: without it BDMinQuadSolver gives kError, which is then a failure.
 * The cuts are those that a bundle method would give: at the stability
 * centre x_bar each diagonal cut is below the value F_k( x_bar ), i.e., it
 * has a nonnegative linearization error, and each vertical row holds. With
 * -M 0 the components start with no cut, and removing cuts may make them
 * empty again; as a bundle method does, the tester then gives the
 * fictitious bound of MasterProblemBlock::set_fictitious_LB() to each
 * component with no diagonal cut and no lower bound, unless there is a
 * global one. With no cut at all, the proximal term alone and no lower
 * bound on the components, each step is also checked against its closed
 * form: d = 0 with the global lower bound (the model is that bound alone),
 * otherwise the projection of - t b on the box (the stabilization alone).
 *
 * The file of -S is a SimpleConfiguration< std::vector< Configuration * > >
 * of BlockSolverConfig, each of which gets a MasterProblemBlock of its own
 * with the same data; all of them are solved, and each Solver is compared
 * with the first one in the status, in the value of the master problem and
 * in the step d; the value is computed by the tester out of d and of its
 * data, which d is also checked to satisfy (the vertical rows, the box, the
 * level and the trust region); the master of the first Solver is also
 * checked to have the vertical rows of the data, in each component and in
 * all [see MasterProblemBlock::get_vertical_count()]. The trust region and
 * no stabilization give a linear master, whose optimal d need not be
 * unique: there only the value is compared; the value of the level master
 * is || d ||^2 / 2, which is off by about | d | times the error on d:
 * there only d is compared. A master that the first Solver finds
 * infeasible or unbounded (an empty level set, in the primal or in the dual
 * form) is matched by the same status, or by kStopIter or an error of a
 * Solver that cannot tell (e.g., HPIPMMILPSolver), which is reported as
 * such.
 * A Solver that throws std::invalid_argument on the master problem, i.e.,
 * that does not handle it, is reported as "n.a." and left out from then
 * on. Then, for a number of rounds, the master problems are changed in the
 * same way and solved again; what is changed is coded bit-wise in -k: 1
 * cuts added, 2 cuts removed, 4 the centre moved to x_bar + d of the first
 * Solver (the serious step), with the values F_k( x_bar ) at the new
 * centre, 8 t, 16 the box, 32 the lower bounds, 64 the level and 128 the
 * linear part.
 *
 * With -r tol and the dual master problem, a copy of the master problem of
 * the first Solver is given the lazy reference of tolerance tol [see
 * MasterProblemBlock::set_xref_tol()], which is the same problem written at
 * a point x_ref that lags behind x_bar, and is compared with it as any
 * other Solver is.
 *
 * With -a r, a copy of the master problem of the first Solver recomputes
 * the constants of its cuts from their raw constants at every r-th move of
 * the centre [see MasterProblemBlock::set_alpha_refresh()], which is the
 * same problem up to the roundings, and is compared with it as any other
 * Solver is.
 *
 * With -p 1, a copy of the master problem of the first Solver is in the
 * other form, primal if -d 1 and dual else, and is compared with it as any
 * other Solver is (a Solver that does not handle that form is n.a.), save
 * that an empty level set is kInfeasible in one form and kUnbounded in the
 * other.
 * Then, for each master problem solved to optimality, of every Solver, the
 * quantities it gives to a bundle method are checked against those of the
 * proximal master with its step scale \f$ \tilde{t} \f$ [see
 * MasterProblemBlock::get_step_scale()]: with \f$ \hat{g} \f$ the
 * normalized aggregate z*, \f$ \hat{e} \f$ the aggregated error Sigma*
 * and \f$ D^* \f$ of MasterProblemBlock::get_conjugate_stabilization(),
 * \f[
 *   d^* = - \tilde{t} \hat{g} \; , \quad
 *   - v^* = \hat{e} + 2 D^*_{\tilde{t}}( \hat{g} ) \; , \quad
 *   0 \leq \Delta^* = \hat{e} + D^*_{\tilde{t}}( \hat{g} ) \leq - v^*
 * \f]
 * under the quadratic stabilizations, and - v* = Delta* = Sigma* +
 * D*_t( z* ) under the trust region, whose d* is not a multiple of z*, and
 * with no stabilization, where z* = 0; and between the two forms of the
 * first Solver v*, Sigma*, || z* ||^2, the mass of the rows and the step
 * scale must be the same (if the master is linear, so that d* need not be
 * unique, v* and Delta* alone).
 *
 * With -i eps, every Solver but the first is given the improvement cutoff
 * eps, i.e., dblLwCutOff = C - eps, C the value of the master at the centre
 * with the model at F_k( x_bar ), which is that of the function there plus
 * MasterProblemBlock::get_objective_shift(); with -u eps, dblUpCutOff =
 * C - eps, given to the Solver directly. Both put the master problems in the
 * raw form [see MasterProblemBlock::set_v2_form()], and compare get_ub() of
 * each Solver with that of the first, both in the frame of the Objective. A
 * Solver that returns kCutOff is checked instead of compared: get_ub() must
 * reach dblLwCutOff, with the value of the d it gives equal to get_ub() and
 * below the cutoff, or get_lb() must reach dblUpCutOff, with the optimum of
 * the first Solver not below it, i.e., get_lb() a valid bound. With both, a
 * Solver stopped at the upper cutoff with no point gives kCutOff with no
 * solution read, as with -u alone.
 *
 * The proximal parameter t, drawn at the start and at each change of t, is
 * uniform in [ 0.1 , 10.1 ], or log-uniform in [ tmin , tmax ] with -t and
 * -T, which reach the very large and the very small t (tmin == tmax gives a
 * constant t); with the trust region it is the radius.
 *
 * With -I p, each new level is put with probability p below a lower bound of
 * the model over the box, the global lower bound or the sum of the lower
 * bounds of the components plus the least b d on the box, so that the level
 * set is empty and the master problem has no solution, as when a level
 * bundle method sets its level below min f; the level stays below that bound
 * when the box, the lower bounds or the linear part change. It needs the
 * level (-s 1 or 2) and a bound on the model (-L 1 or -g 1, and with -b 1
 * either -g 1 or the box on all the variables, -x 2), and the first Solver
 * is then expected to give kInfeasible (kUnbounded on the dual master).
 *
 * The rounds can also follow the sequences of master problems of a bundle
 * method: -A and -R give the cuts added and removed in a round, instead of
 * -m both, so that with -A larger than -R the bundle grows, up to the -B
 * slots of each component; with -W w, a removal takes with probability
 * -O one of the cuts whose multiplier in the master of the first Solver
 * has been zero in its last w solves, if any, else one at random; with -w
 * of the rounds [see round_period() in common_utils.h] the serious step,
 * t and the level can change every few rounds instead of at random (e.g.,
 * -w 4:5,72:3). With -X r, after the r-th round and at each one after it,
 * a Solver but the first whose mean time of the re-solves is more than -F
 * times the least one is dropped, i.e., it is no longer changed nor
 * solved, and it is reported as "dropped".
 *
 * With -C 0 each Solver is checked by itself, as a bundle method sees it,
 * and none is compared with the first one, so that no reference has to be
 * solved; -C 2 does both, -C 1 (the default) compares alone. The sequence
 * is then that of the tester alone, the same for every Solver, every
 * stabilization and both forms: the move of the centre is a fraction in
 * [ 0.25 , 1 ] of a trial step, - t z with z the aggregate of random convex
 * weights on the diagonal cuts, leaning toward those of small linearization
 * error, projected on the box and cut back to keep the vertical rows; the
 * level, drawn with any stabilization, lies between the model at the trial
 * point and at x_bar, so that each master has a solution unless -I has
 * emptied its level set, which -C 0 allows with any stabilization; if the
 * trial step does not decrease the model (e.g., it is zero, since the
 * aggregate z or its projection on the box is), the level is above the
 * model at x_bar, so that d = 0 is the solution in the interior of the
 * level set; the old cuts of -W are those not active at the trial point.
 * With -y p, in a round with probability p, a pair of vertical rows b + g x
 * <= 0 and b' - g x <= 0 of a random component, whose sum is 0 <= - e with
 * e > 0, makes the master empty (the first row holds at x_bar, the second
 * cuts it off); since the removals would seldom hit one of its rows, the
 * master would then stay empty for ever, hence in each round after every
 * vertical row is removed with probability 1/2 (the one that cuts x_bar off
 * with its mate), until the pair is broken. An empty master, by -I or by
 * -y, is kInfeasible in the primal form and kUnbounded in the dual one, the
 * same verdict for every Solver, and a Solver that gives a solution of it
 * fails, while one that stops with no verdict (kStopIter or an error) is
 * counted as such; an exception of a Solver other than
 * std::invalid_argument is a failure of that solve. Each master is then
 * certified by the dual value D of the multipliers that the Solver writes
 * in it (get_theta(), get_gamma(), get_lambda(), get_r() and
 * get_level_multiplier()), its minimum over the box in closed form: the
 * relative gap between the value of d and D, the negative multipliers and
 * the residuals of the simplex rows must be within -G, the default 1e-6;
 * at the end, a line "<Solver> cert:" gives the solves certified, the
 * failures, the worst gap and feasibility and how many solves reached
 * each decade of accuracy and the empty masters, told and untold, a line
 * "sequence:" the masters, those empty by their level set and by a pair of
 * -y, and those with a zero trial step (with -f also the mean number of
 * feasibility cuts in a master), and a line "<Solver> time:" the
 * time of its solves split, as a first approximation, into that of the
 * routine of the library of the back-end that solves (the ePhaseSolve of
 * MILPSolver::get_phase_time(), all of it for a Solver that does not tell
 * it, as BDMinQuadSolver), that of the interface, i.e., the rest of
 * compute() and the reading of the solution (the Modification and the
 * calls of the library that change and set up its model, which can do real
 * work, e.g., a factorization), and that of the changes of its master
 * problem by the tester. With -C 0, -i, -u, -r and -a are not allowed.
 *
 * With -f m the vertical rows are those that a bundle method gets on a
 * function with a constraint part, e.g., the feasibility cuts of a Benders
 * decomposition: each component k has a feasible region C_k = { x : A_k x
 * <= beta_k } of m facets (the rows of A_k uniform in [ -1 , 1 ]^n, x_bar
 * at a distance bscale Z from each facet), and a cut that -V makes
 * vertical in a round with no serious step is the facet of C_k most
 * violated at the trial point x_bar + s of the masters just solved (s the
 * trial step of the tester, or the step of the first Solver with -C 1),
 * i.e., the feasibility cut of an oracle there, which cuts the trial point
 * off and holds at x_bar; if the trial point is in C_k, or if there is
 * none (the first master, a serious step, whose trial point is the new
 * centre), the cut is diagonal, the subgradient of an oracle at a feasible
 * point. A serious step stays in every C_k, cut back to 0.5 times the
 * largest move in them, as a bundle method moves only to a feasible point.
 * Each facet is added to the MasterProblemBlock as BundleSolver adds the
 * vertical linearization of a component [see MasterProblemBlock::add_cut()],
 * with no v_k in its row, and, as BundleSolver keeps the vertical items
 * out of base with the trust region and with no stabilization [see
 * intVrtMng], the vertical rows are then not removed (save by the recovery
 * of -y, or to make room when every slot is in use); a facet that has left
 * the master comes back when it is violated again, as in a Benders
 * decomposition, whose feasibility cuts are finitely many. Since each one
 * cuts off the point toward which the masters move, they are active in
 * the next masters, where the random ones of -V alone mostly are not.
 *
 * With -P 1 the periods c of -w are mean ones: in each round each change
 * with a period happens with probability 1 / c, drawn from the generator
 * of the tester, so that all the combinations of the changes happen, alone
 * and together (e.g., -P 1 -w 4:3,72:5,16:10, the centre with probability
 * 1/3, t and the level 1/5, the box 1/10). With -o i[-j][,...] only the
 * entries i (to j) of the list of -S are used, counted from 1, e.g., to
 * leave out of the dual form a Solver that solves both forms at once, or
 * one left out of the larger master problems.
 *
 * With -L 2 the lower bound of each component is a flat cut, g = 0, which
 * is never removed and whose constant is changed as the bound would be;
 * with -x 10 D + S the box is on few (D = 1), many (2) or all (3) the
 * variables, drawn one by one, on the lower (S = 1), upper (2) or both
 * (3) sides; -z and -Z scale the values of the function and the width of
 * the box. With -k 256 and 512, -Y variables are added and removed in a
 * round [see MasterProblemBlock::add_vars() and remove_vars()], as in a
 * generation of variables: they are born at x_bar_j = 0 with the lower
 * bound 0 and a random coefficient in every cut, and only variables with
 * x_bar_j = 0 are removed, so that F_k( x_bar ) and the linearization
 * errors do not change.
 *
 * With -v 2, the time of the solves of each Solver is printed at the end,
 * that of each :MILPSolver also split as MILPSolver::get_phase_time() does
 * (the time in compute(), in its model, in guts_of_compute(), in the calls
 * of the library of the back-end that set it up and that solve, and in
 * reading the solution), with the time of the interface between the Block
 * and the back-end, that of compute() and of the solution less that of the
 * library. With -v 3, also a line "time <round> <Solver> <s> <status>"
 * for each solve and one "bundle <round> <cuts> <old>" with the cuts of
 * the master problem and the old ones of -W (followed with -C 0 and 2 by
 * "seq" and a digest of the sequence of the tester), the round being -1 at
 * the start, and at the end the time of the first solve of each Solver and
 * that of its re-solves, with their number and mean.
 *
 * \author Donato Meoli \n
 *         Dipartimento di Informatica \n
 *         Universita' di Pisa \n
 *
 * \copyright &copy; by Donato Meoli
 */
/*--------------------------------------------------------------------------*/
/*------------------------------ INCLUDES ----------------------------------*/
/*--------------------------------------------------------------------------*/

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "common_utils.h"

// the SMS++ classes from the C++20 modules if SMSPP_TESTS_IMPORT is defined
// [see SMSpp_TESTS_IMPORT in CMakeLists.txt of the tests], else from the
// headers
#ifdef SMSPP_TESTS_IMPORT
import smspp;
import smspp.milpsolver;
#else
#include "BlockSolverConfig.h"
#include "MasterProblemBlock.h"
#include "MILPSolver.h"
#endif

/*--------------------------------------------------------------------------*/
/*-------------------------------- USING -----------------------------------*/
/*--------------------------------------------------------------------------*/

using namespace std;

using namespace SMSpp_di_unipi_it;

/*--------------------------------------------------------------------------*/
/*------------------------------- GLOBALS ----------------------------------*/
/*--------------------------------------------------------------------------*/

static int nvar = 10;     ///< number of variables (-N)
static int ncmp = 1;      ///< number of hard components (-K)
static int ncut = 5;      ///< initial cuts of each component (-M)
static double pvert = 0;  ///< probability that a cut is vertical (-V)
static int lbmode = 0;    ///< 1: a lower bound on each component (-L)
static int stab = 0;      ///< the stabilization, as intMPStbl (-s)
static bool level;        ///< true if stab has the level (1 or 2)
static int boxmode = 0;   ///< 0 none, 1 half the variables, 2 all, 10 D +
			  ///< S a fraction D on the sides S (-x)
static int linpart = 0;   ///< 1: a linear part b (-b)
static int dualmode = 0;  ///< 1: the dual master problem (-d)
static int glbmode = 0;   ///< 1: a global lower bound (-g)
static double xref = 0;   ///< tolerance of the lazy reference (-r)
static int aref = 0;      ///< moves between exact constants (-a)
static double impr = Inf< double >();  ///< the improvement cutoff (-i)
static double upcut = Inf< double >();  ///< eps of the upper cutoff (-u)
static bool cutoffs = false;  ///< true with -i or -u: the raw form
static double tmin = 0;    ///< the smallest t, 0 for [ 0.1 , 10.1 ] (-t)
static double tmax = 0;    ///< the largest t, 0 for [ 0.1 , 10.1 ] (-T)
static double pinf = 0;    ///< probability of an empty level set (-I)
static int pform = 0;      ///< 1: the first master also in the other form
                           ///< (-p)
static int nadd = -1;      ///< cuts added in a round, -1 for -m (-A)
static int nrem = -1;      ///< cuts removed in a round, -1 for -m (-R)
static int maxcut = 0;     ///< slots of each component, 0 for 3 M + 10 (-B)
static int wzero = 0;      ///< solves with a zero multiplier that make a cut
			   ///< old, 0 for none (-W)
static double pold = 1;    ///< probability of removing an old cut (-O)
static int droprnd = 0;    ///< rounds before the early drop, 0 none (-X)
static double dropf = 10;  ///< factor of the early drop (-F)
static int cmpmode = 1;    ///< 1 compare with the first Solver, 0 certify
			   ///< each one by itself, 2 both (-C)
static bool indep = false;  ///< true if cmpmode != 1: the sequence of the
			    ///< tester alone
static double certbar = 1e-6;  ///< the bar of the certificate (-G)
static int nyvar = 1;      ///< variables added or removed in a round (-Y)
static double vscale = 1;  ///< scale of the values (-z)
static double bscale = 1;  ///< scale of the box (-Z)
static int pmean = 0;      ///< 1: the periods of -w are mean ones (-P)
static double pplant = 0;  ///< probability of an empty pair of vertical
			   ///< rows in a round (-y)
static int fcut = 0;       ///< facets of the feasible region of each
			   ///< component, 0 for none (-f)
static std::vector< int > only;  ///< the entries of -S used, all if empty
				 ///< (-o)

static const double vtol = 1e-6;  ///< relative tolerance on the value
static const double dtol = 1e-5;  ///< relative tolerance on d

/// with -C 0 and 2, the rounds of the sequence of the tester: the masters,
/// those empty by their level set and by a pair of -y, and those whose
/// trial step is zero
static int nseq = 0 , nelev = 0 , neplant = 0 , nztrial = 0;
static long nfacrow = 0;  ///< with -f, the facets in the masters, summed

static std::mt19937 rg;
static std::uniform_real_distribution< double > U( -1 , 1 );
static std::uniform_real_distribution< double > Z( 0 , 1 );

/*--------------------------------------------------------------------------*/
// the data of the master problem, the same for all the Solver

struct Cut
{
 int k;                    ///< the component
 int slot;                 ///< the name of the cut in the master problem
 std::vector< double > g;  ///< the coefficients
 double b;                 ///< the constant
 bool vert;                ///< true if a vertical row
 int zero = 0;             ///< consecutive solves of the first Solver with
			   ///< a zero multiplier, with -W, or with no
			   ///< activity at the trial point, with -C 0 or 2
 bool flat = false;        ///< true if the lower bound of -L 2
 int plant = -1;           ///< the pair of -y of the row, -1 if none
 bool neg = false;         ///< true if the row of the pair that cuts x_bar
			   ///< off
 int fac = -1;             ///< with -f, the facet of C_k of the row, -1
			   ///< if none
 };

static int bsize;                     ///< slots of each component
static std::vector< Cut > cuts;       ///< the cuts in the master problem
static std::vector< int > free_slot;  ///< the slots not in use
static std::vector< double > x_bar;   ///< the stability centre
static std::vector< double > F;       ///< F_k( x_bar )
static std::vector< double > LB;      ///< the lower bounds
static std::vector< double > L , Ub;   ///< the box
static std::vector< double > bvec;    ///< the linear part
static double t = 1;                  ///< the proximal parameter
static double lev = Inf< double >();  ///< the level
static bool lev_empty = false;        ///< true if the level set is empty
static double GLB = -Inf< double >();  ///< the global lower bound
static std::vector< bool > fict;      ///< the fictitious bounds on
static std::vector< double > trial;   ///< the trial step of the tester
static std::vector< bool > born;      ///< the variables added by -k 256
/// with -f, the feasible region C_k = { x : A_k x <= beta_k } of each
/// component, of which the feasibility cuts are facets
static std::vector< std::vector< std::vector< double > > > facA;
static std::vector< std::vector< double > > facB;

/*--------------------------------------------------------------------------*/
// true if the master has no quadratic term: the trust region, and no
// stabilization at all, which is the trust region with an infinite radius

static bool linear_master( void )
{
 return( ( stab == MasterProblemBlock::kTrustRegion ) ||
	 ( stab == MasterProblemBlock::kNone ) );
 }

/*--------------------------------------------------------------------------*/
// one MasterProblemBlock for each BlockSolverConfig

struct Master
{
 MasterProblemBlock * mpb;
 Configuration * bsc;
 std::string name;
 bool na = false;  ///< true if its Solver does not handle the master
 bool cut = false;  ///< true if its Solver is given the cutoff of -i
 int status = 0;
 double secs = 0;   ///< the time of its solves
 double first = 0;       ///< the time of its first solve
 double last = 0;        ///< the time of its last solve
 int nsolve = 0;         ///< the number of its solves
 int dropped = -1;       ///< the round after which it is dropped (-X)
 double value = 0;  ///< the value of the master problem at d
 double viol = 0;   ///< the violation of the rows and of the box by d
 double lb = 0 , ub = 0;  ///< get_lb() and get_ub() of its Solver
 std::vector< double > d;
 bool dual = false;  ///< true if the dual master problem
 /// the certificate of -C 0 and 2: solves, failures, those with no dual
 /// solution, worst gap and feasibility, solves per decade of accuracy
 int ncert = 0 , nfail = 0 , nodual = 0;
 double wgap = 0 , wfeas = 0;
 std::array< int , 17 > hist{};
 /// the empty masters of -C 0 and 2, those it has told so and those it has
 /// stopped on with no verdict
 int nempty = 0 , ntold = 0 , nuntold = 0;
 std::string thrown;  ///< what its Solver has thrown in the last solve
 /// the time of the routine of the library that solves (that of all the
 /// solves if its Solver does not tell it) and that of the changes of its
 /// master problem
 double tlib = 0 , tchg = 0;
 /// the time of each phase of its solves, if its Solver is a :MILPSolver
 std::array< double , MILPSolver::e_last_phase > phase{};
 };

static std::vector< Master > masters;

static int other_form = -1;  ///< the master of the other form of -p, if any

/*--------------------------------------------------------------------------*/

static double dot( const std::vector< double > & a ,
		   const std::vector< double > & x )
{
 double s = 0;
 for( int j = 0 ; j < int( x.size() ) ; ++j )
  s += a[ j ] * x[ j ];
 return( s );
 }

/*--------------------------------------------------------------------------*/
// F_k( x_bar ): above all the diagonal cuts of k, and above its lower bound

static void set_values( void )
{
 for( int k = 0 ; k < ncmp ; ++k ) {
  double f = -Inf< double >();
  for( const auto & c : cuts )
   if( ( c.k == k ) && ( ! c.vert ) )
    f = std::max( f , c.b + dot( c.g , x_bar ) );
  if( f == -Inf< double >() )
   f = 0;
  f += vscale * Z( rg );
  if( ( LB.size() == std::size_t( ncmp ) ) && ( LB[ k ] > f ) )
   f = LB[ k ] + vscale * Z( rg );
  F[ k ] = f;
  }
 }

/*--------------------------------------------------------------------------*/
// with -f, the facet of C_k most violated at x_bar + s, by more than 1e-9
// times its scale, among those not in the master, -1 if none: the
// feasibility cut of an oracle at that trial point (which the step of a
// Solver keeps in the master only to its tolerance)

static int violated_facet( int k , const std::vector< double > & s )
{
 std::vector< bool > in( facA[ k ].size() , false );
 for( const auto & c : cuts )
  if( ( c.k == k ) && ( c.fac >= 0 ) )
   in[ c.fac ] = true;
 int best = -1;
 double worst = 0;
 for( std::size_t j = 0 ; j < facA[ k ].size() ; ++j ) {
  if( in[ j ] )
   continue;
  const auto & a = facA[ k ][ j ];
  const double v = dot( a , x_bar ) + dot( a , s ) - facB[ k ][ j ];
  const double sc = std::max( 1.0 , std::abs( facB[ k ][ j ] ) );
  if( v > std::max( worst , 1e-9 * sc ) ) {
   worst = v;
   best = int( j );
   }
  }
 return( best );
 }

/*--------------------------------------------------------------------------*/
// a new cut of component k, with a nonnegative linearization error at x_bar
// if diagonal, holding at x_bar if vertical; with -f, a vertical row is the
// facet a x <= beta of C_k most violated at the trial point x_bar + s of
// the masters just solved, the feasibility cut of the oracle there, and
// the cut is diagonal if there is no trial point (s == nullptr) or if it is
// in C_k

static Cut new_cut( int k , const std::vector< double > * s = nullptr )
{
 Cut c;
 c.k = k;
 c.slot = free_slot.back();
 free_slot.pop_back();
 c.g.resize( nvar );
 for( auto & gj : c.g )
  gj = U( rg );
 c.vert = Z( rg ) < pvert;
 const double e = vscale * Z( rg );
 c.b = ( c.vert ? 0 : F[ k ] ) - dot( c.g , x_bar ) - e;
 if( c.vert && fcut ) {
  const int j = ( s && ( int( s->size() ) == nvar ) )
		? violated_facet( k , *s ) : -1;
  if( j >= 0 ) {
   c.g = facA[ k ][ j ];
   c.b = - facB[ k ][ j ];
   c.fac = j;
   }
  else {
   c.vert = false;
   c.b = F[ k ] - dot( c.g , x_bar ) - e;
   }
  }
 return( c );
 }

/*--------------------------------------------------------------------------*/

// the box around x_bar: on no, half or all the variables with -x 0, 1 and
// 2, both sides; with -x 10 D + S on a fraction of them, D = 1 few (15%),
// 2 many (60%), 3 all, drawn one by one, on the side S = 1 lower, 2 upper,
// 3 both; a variable of -k 256 has the lower bound 0 at which it is born

static bool full_box( void )
{
 return( ( boxmode == 2 ) || ( boxmode == 33 ) );
 }

static void new_box( void )
{
 L.assign( nvar , -Inf< double >() );
 Ub.assign( nvar , Inf< double >() );
 const double dens = ( boxmode < 10 ) ? 0 :
		     ( boxmode / 10 == 1 ) ? 0.15 :
		     ( boxmode / 10 == 2 ) ? 0.6 : 1;
 const int side = ( boxmode < 10 ) ? 3 : boxmode % 10;
 for( int j = 0 ; j < nvar ; ++j ) {
  const bool boxed = ( boxmode < 10 )
		     ? ( ( boxmode == 2 ) || ( ( boxmode == 1 ) && ( j % 2 ) ) )
		     : ( Z( rg ) < dens );
  const bool nat = ( j < int( born.size() ) ) && born[ j ];
  if( nat )
   L[ j ] = 0;
  if( boxed ) {
   if( ( side != 2 ) && ( ! nat ) )
    L[ j ] = x_bar[ j ] - bscale * Z( rg );
   if( side != 1 )
    Ub[ j ] = x_bar[ j ] + bscale * Z( rg );
   }
  }
 }

/*--------------------------------------------------------------------------*/

// the lower bounds of the components, with -L 2 as the flat cuts g = 0,
// one for each component, never removed, whose constant is changed

static void new_LB( void )
{
 LB.assign( ncmp , -Inf< double >() );
 if( lbmode )
  for( int k = 0 ; k < ncmp ; ++k ) {
   const double v = F[ k ] - 1 - 3 * Z( rg );
   if( lbmode == 1 ) {
    LB[ k ] = v;
    continue;
    }
   auto c = std::find_if( cuts.begin() , cuts.end() , [ k ]( const Cut & o ) {
    return( o.flat && ( o.k == k ) );
    } );
   if( c != cuts.end() ) {
    c->b = v;
    continue;
    }
   Cut f;
   f.k = k;
   f.slot = free_slot.back();
   free_slot.pop_back();
   f.g.assign( nvar , 0 );
   f.b = v;
   f.vert = false;
   f.flat = true;
   cuts.push_back( f );
   }
 GLB = -Inf< double >();
 if( glbmode ) {
  GLB = - 1 - 3 * Z( rg );
  for( double fk : F )
   GLB += fk;
  }
 }

/*--------------------------------------------------------------------------*/
// a lower bound on the model m( x ) of value_of() over the box: the global
// lower bound, or the sum of the lower bounds of the components plus the
// least b d on the box, which needs the box on all the variables if there
// is a linear part [see the checks of -I in main()]

static double comp_LB( int k )
{
 if( lbmode != 2 )
  return( LB[ k ] );
 for( const auto & c : cuts )
  if( c.flat && ( c.k == k ) )
   return( c.b );
 return( -Inf< double >() );
 }

static double model_LB( void )
{
 double m = -Inf< double >();
 if( lbmode && ( ( ! linpart ) || full_box() ) ) {
  m = 0;
  for( int k = 0 ; k < ncmp ; ++k )
   m += comp_LB( k );
  if( linpart )
   for( int j = 0 ; j < nvar ; ++j )
    m += std::min( bvec[ j ] * ( L[ j ] - x_bar[ j ] ) ,
		   bvec[ j ] * ( Ub[ j ] - x_bar[ j ] ) );
  }
 if( glbmode )
  m = std::max( m , GLB );
 return( m );
 }

/*--------------------------------------------------------------------------*/
// a level below the lower bound of the model, i.e., an empty level set

static void empty_level( void )
{
 lev = model_LB() - 0.1 - Z( rg );
 }

/*--------------------------------------------------------------------------*/
// a level below the value at x_bar, which asks for a decrease, or, with
// probability pinf (-I), below the lower bound of the model

static double model_at( const std::vector< double > & d ,
			double * viol = nullptr );
static void trial_step( void );

// a level above the model m0 at x_bar, for a trial step that does not
// decrease the model (e.g., a zero one, if the aggregate z or its
// projection on the box is 0): a fraction w of the way to f( x_bar ) =
// sum_k F_k( x_bar ), or of 0.1 times the scale of the values if the model
// is f there, so that d = 0 is in the interior of the level set and is the
// solution, instead of a level set that may be a single point

static double above_centre( double m0 , double w )
{
 double f = 0;
 for( double fk : F )
  f += fk;
 return( m0 + w * std::max( f - m0 , 0.1 * vscale ) );
 }

static void new_level( void )
{
 // the sequence of the tester alone: the level is drawn whatever the
 // stabilization, between the model at the trial step and at x_bar, so
 // that the trial point is in the level set and d = 0 is not its solution
 // (or at the model at x_bar if the trial step does not decrease it), or
 // with probability pinf below the lower bound of the model
 if( indep ) {
  const double u = Z( rg ) , w = Z( rg );
  lev_empty = ( pinf > 0 ) && ( u < pinf );
  if( lev_empty ) {
   lev = model_LB() - 0.1 - w;
   return;
   }
  const double m0 = model_at( std::vector< double >( nvar , 0 ) );
  const double mt = model_at( trial );
  lev = ( mt < m0 ) ? mt + w * ( m0 - mt ) : above_centre( m0 , w );
  return;
  }
 lev = Inf< double >();
 lev_empty = false;
 if( level ) {
  if( ( pinf > 0 ) && ( Z( rg ) < pinf ) ) {
   lev_empty = true;
   empty_level();
   return;
   }
  double f = 0;
  for( double fk : F )
   f += fk;
  lev = f - 0.1 - Z( rg );
  }
 }

/*--------------------------------------------------------------------------*/
// a new t: uniform in [ 0.1 , 10.1 ], or log-uniform in [ tmin , tmax ]
// with -t and -T, i.e., tmin with tmin == tmax

static void new_t( void )
{
 if( tmin > 0 )
  t = tmin * std::pow( tmax / tmin , Z( rg ) );
 else
  t = 0.1 + 10 * Z( rg );
 }

/*--------------------------------------------------------------------------*/

static void generate( void )
{
 // with -L 2 a slot more in each component, that of the flat cut
 bsize = ( maxcut > 0 ? maxcut : 3 * ncut + 10 ) + ( lbmode == 2 );
 free_slot.clear();
 for( int s = ncmp * bsize - 1 ; s >= 0 ; --s )
  free_slot.push_back( s );
 x_bar.resize( nvar );
 for( auto & xj : x_bar )
  xj = U( rg );
 // with -f, the facets a x <= beta of each C_k, a uniform in [ -1 , 1 ]^n
 // and x_bar at the distance bscale Z from each of them
 if( fcut ) {
  facA.assign( ncmp , std::vector< std::vector< double > >( fcut ) );
  facB.assign( ncmp , std::vector< double >( fcut ) );
  for( int k = 0 ; k < ncmp ; ++k )
   for( int j = 0 ; j < fcut ; ++j ) {
    auto & a = facA[ k ][ j ];
    a.resize( nvar );
    for( auto & aj : a )
     aj = U( rg );
    facB[ k ][ j ] = dot( a , x_bar ) +
		     bscale * Z( rg ) * std::sqrt( dot( a , a ) );
    }
  }
 F.assign( ncmp , 0 );
 set_values();
 for( int k = 0 ; k < ncmp ; ++k )
  for( int i = 0 ; i < ncut ; ++i )
   cuts.push_back( new_cut( k ) );
 set_values();
 new_LB();
 new_box();
 bvec.assign( nvar , 0 );
 if( linpart )
  for( auto & bj : bvec )
   bj = 0.5 * U( rg );
 new_t();
 if( indep )
  trial_step();
 new_level();
 }

/*--------------------------------------------------------------------------*/
// what the bound on the model in the frame of the tester, b d + sum_k
// F_k( x ), is less in the frame of the master: that of the stability
// centre, sum_k F_k( x_bar ), or, in the raw form, where it bounds
// b x + sum_k F_k( x ), - b x_bar

static double model_frame( void )
{
 if( cutoffs )
  return( - dot( bvec , x_bar ) );
 double f = 0;
 for( double fk : F )
  f += fk;
 return( f );
 }

/*--------------------------------------------------------------------------*/
// the global lower bound of m, in the frame of the master

static void set_GLB( MasterProblemBlock * m )
{
 if( glbmode )
  m->set_global_LB( GLB - model_frame() );
 }

/*--------------------------------------------------------------------------*/
// the level of m, in the frame of the master as the global lower bound

static void set_lev( MasterProblemBlock * m )
{
 if( level )
  m->set_f_lev( lev - model_frame() );
 }

/*--------------------------------------------------------------------------*/
// the MasterProblemBlock of a BlockSolverConfig, with the data above, the
// lazy reference of tolerance tol, the exact constants every r moves and
// the form of -d, or the other one with other

static MasterProblemBlock * build( Configuration * bsc , double tol = 0 ,
				   int r = 0 , bool other = false )
{
 auto mpb = new MasterProblemBlock();
 if( cutoffs )
  mpb->set_v2_form( 1 );
 mpb->configure( other ? bool( dualmode ) : ( ! dualmode ) , ncmp * bsize ,
		 nvar , ncmp , {} , {} ,
		 MasterProblemBlock::stabilization_type( stab ) );
 mpb->set_xref_tol( tol );
 mpb->set_alpha_refresh( r );
 mpb->generate_abstract_variables();
 mpb->generate_abstract_constraints();
 if( linpart )
  mpb->set_linear_part( bvec );
 mpb->generate_objective();
 mpb->set_box( L , Ub );
 static_cast< BlockSolverConfig * >( bsc )->apply( mpb );
 mpb->set_t( t );
 mpb->set_reference( x_bar , F );
 for( int k = 0 ; k < ncmp ; ++k )
  mpb->set_LB( k , LB[ k ] );
 set_GLB( mpb );
 set_lev( mpb );
 for( const auto & c : cuts )
  mpb->add_cut( c.k , c.slot , std::vector< double >( c.g ) , c.b , c.vert );
 // the level is known: the master is the projection on the level set from
 // the first solve, without the proximal one of a bundle method before it
 if( stab == MasterProblemBlock::kLevel )
  mpb->remove_initial_level_objective();
 return( mpb );
 }

/*--------------------------------------------------------------------------*/
// the same change on every master problem, whose time is that of the
// changes of each master

template< class F_t >
static void on_all( F_t f )
{
 for( auto & m : masters )
  if( m.dropped < 0 ) {
   const auto start = std::chrono::steady_clock::now();
   f( m.mpb );
   m.tchg += std::chrono::duration< double >(
	       std::chrono::steady_clock::now() - start ).count();
   }
 }

/*--------------------------------------------------------------------------*/
// with -y, true if a pair of vertical rows empties the master problem

static bool planted( void )
{
 return( std::any_of( cuts.begin() , cuts.end() , []( const Cut & c ) {
  return( c.plant >= 0 );
  } ) );
 }

/*--------------------------------------------------------------------------*/
// true if the master problem has no solution by construction: its level
// set is empty (-I), or a pair of vertical rows of -y is in it

static bool empty_master( void )
{
 return( ( level && lev_empty ) || planted() );
 }

/*--------------------------------------------------------------------------*/
// true if component k has no diagonal cut and no lower bound, and there is
// no global one: a bundle method gives it the fictitious bound [see
// sync_fict()]

static bool wants_fict( int k )
{
 for( const auto & c : cuts )
  if( ( c.k == k ) && ( ! c.vert ) )
   return( false );
 return( ( LB[ k ] == -Inf< double >() ) && ( ! glbmode ) );
 }

/*--------------------------------------------------------------------------*/
// the fictitious bound of a bundle method on every component with no
// diagonal cut and no lower bound, unless there is a global one [see
// MasterProblemBlock::set_fictitious_LB()]; an active one is set again,
// since set_reference() and set_LB() rebuild the bound of the component

static void sync_fict( void )
{
 fict.resize( ncmp , false );
 for( int k = 0 ; k < ncmp ; ++k ) {
  const bool want = wants_fict( k );
  if( want || ( fict[ k ] && ( LB[ k ] == -Inf< double >() ) ) )
   on_all( [ & ]( MasterProblemBlock * m ) {
    m->set_fictitious_LB( k , want );
    } );
  fict[ k ] = want;
  }
 }

/*--------------------------------------------------------------------------*/
// the trial step of the tester, the same for every Solver and every
// stabilization: convex weights theta on the diagonal cuts of each
// component, u_i exp( - alpha_i / abar_k ) normalized, u_i uniform in
// [ 0 , 1 ] and abar_k the mean linearization error alpha_i = F_k - b_i -
// g_i x_bar of the component, i.e., a random feasible solution of the dual
// master problem leaning toward the cuts with small error, give z = b +
// sum_i theta_i g_i and the step - t z; that projected on the box, which
// contains x_bar, is s, and the trial step is tau s, tau the largest one in
// [ 0 , 1 ] by which each vertical row, which holds at x_bar, still holds

static void trial_step( void )
{
 std::vector< double > z( bvec ) , al( cuts.size() , 0 ) , abar( ncmp , 0 );
 std::vector< int > nd( ncmp , 0 );
 for( std::size_t i = 0 ; i < cuts.size() ; ++i )
  if( ! cuts[ i ].vert ) {
   const auto & c = cuts[ i ];
   al[ i ] = std::max( 0.0 , F[ c.k ] - c.b - dot( c.g , x_bar ) );
   abar[ c.k ] += al[ i ];
   ++nd[ c.k ];
   }
 std::vector< double > w( cuts.size() , 0 ) , sw( ncmp , 0 );
 for( std::size_t i = 0 ; i < cuts.size() ; ++i )
  if( ! cuts[ i ].vert ) {
   const int k = cuts[ i ].k;
   const double ab = std::max( abar[ k ] / nd[ k ] , 1e-12 );
   w[ i ] = Z( rg ) * std::exp( - al[ i ] / ab );
   sw[ k ] += w[ i ];
   }
 for( std::size_t i = 0 ; i < cuts.size() ; ++i )
  if( ( ! cuts[ i ].vert ) && ( sw[ cuts[ i ].k ] > 0 ) )
   for( int j = 0 ; j < nvar ; ++j )
    z[ j ] += w[ i ] / sw[ cuts[ i ].k ] * cuts[ i ].g[ j ];
 std::vector< double > sv( nvar );
 for( int j = 0 ; j < nvar ; ++j )
  sv[ j ] = std::clamp( x_bar[ j ] - t * z[ j ] , L[ j ] , Ub[ j ] ) -
	    x_bar[ j ];
 // the row of a pair of -y that cuts x_bar off is left out, as no step
 // keeps it
 double tau = 1;
 for( const auto & c : cuts )
  if( c.vert && ( ! c.neg ) ) {
   const double gs = dot( c.g , sv );
   if( gs > 0 )
    tau = std::min( tau , std::max( 0.0 , - ( c.b + dot( c.g , x_bar ) ) ) /
			    gs );
   }
 trial.resize( nvar );
 for( int j = 0 ; j < nvar ; ++j )
  trial[ j ] = tau * sv[ j ];
 }

/*--------------------------------------------------------------------------*/
// with -C 0 or 2 and -W, the count of the consecutive rounds in which each
// cut is not active at the trial point of the tester, i.e., a diagonal
// one below the largest of its component by more than 1e-9 relative, a
// vertical one below 0 by more than 1e-9 times the largest | x_j | (and
// 1): this takes the place of the multipliers of the first Solver, the
// cuts with no activity being those that the optimal multipliers ignore

static void count_inactive( void )
{
 if( ( wzero <= 0 ) || ( int( trial.size() ) != nvar ) )
  return;
 std::vector< double > x( x_bar ) , r( cuts.size() );
 double xn = 1;
 for( int j = 0 ; j < nvar ; ++j ) {
  x[ j ] += trial[ j ];
  xn = std::max( xn , std::abs( x[ j ] ) );
  }
 std::vector< double > mk( ncmp , -Inf< double >() );
 for( std::size_t i = 0 ; i < cuts.size() ; ++i ) {
  r[ i ] = cuts[ i ].b + dot( cuts[ i ].g , x );
  if( ! cuts[ i ].vert )
   mk[ cuts[ i ].k ] = std::max( mk[ cuts[ i ].k ] , r[ i ] );
  }
 for( std::size_t i = 0 ; i < cuts.size() ; ++i ) {
  const double m = cuts[ i ].vert ? 0.0 : mk[ cuts[ i ].k ];
  const double sc = cuts[ i ].vert ? xn : std::max( 1.0 , std::abs( m ) );
  cuts[ i ].zero = ( r[ i ] >= m - 1e-9 * sc ) ? 0 : cuts[ i ].zero + 1;
  }
 }

/*--------------------------------------------------------------------------*/
// -k 256: nyvar variables born at x_bar_j = 0, with the lower bound 0 (and
// an upper one if there is a box), as the columns priced in by a
// generation of variables, with a random coefficient in every cut but the
// flat ones of -L 2 and in the linear part, so that F_k( x_bar ) and every
// linearization error stay as they are

static void add_variables( void )
{
 const int n = nyvar;
 MasterProblemBlock::AddedCutCoefficients co(
   ncmp , std::vector< std::vector< double > >( ncmp * bsize ) );
 std::vector< std::vector< double > > as( cuts.size() ,
					  std::vector< double >( n , 0 ) );
 for( std::size_t i = 0 ; i < cuts.size() ; ++i )
  if( ( ! cuts[ i ].flat ) && ( ! cuts[ i ].neg ) )
   for( auto & aj : as[ i ] )
    aj = U( rg );
 // with -f, the facets of each C_k get their coefficients too, and a row
 // of the master that is a facet gets those of its facet
 for( int k = 0 ; k < int( facA.size() ) ; ++k )
  for( auto & a : facA[ k ] )
   for( int j = 0 ; j < n ; ++j )
    a.push_back( U( rg ) );
 for( std::size_t i = 0 ; i < cuts.size() ; ++i )
  if( cuts[ i ].fac >= 0 ) {
   const auto & a = facA[ cuts[ i ].k ][ cuts[ i ].fac ];
   std::copy( a.end() - n , a.end() , as[ i ].begin() );
   }
 // the row of a pair of -y that cuts x_bar off is minus the other one,
 // whose sum stays 0 <= - e
 for( std::size_t i = 0 ; i < cuts.size() ; ++i )
  if( cuts[ i ].neg )
   for( std::size_t h = 0 ; h < cuts.size() ; ++h )
    if( ( h != i ) && ( cuts[ h ].plant == cuts[ i ].plant ) )
     for( int j = 0 ; j < n ; ++j )
      as[ i ][ j ] = - as[ h ][ j ];
 for( std::size_t i = 0 ; i < cuts.size() ; ++i ) {
  auto & c = cuts[ i ];
  co[ c.k ][ c.slot ] = as[ i ];
  c.g.insert( c.g.end() , as[ i ].begin() , as[ i ].end() );
  }
 born.resize( nvar , false );
 const int side = ( boxmode < 10 ) ? 3 : boxmode % 10;
 for( int h = 0 ; h < n ; ++h ) {
  x_bar.push_back( 0 );
  born.push_back( true );
  bvec.push_back( linpart ? 0.5 * U( rg ) : 0 );
  L.push_back( 0 );
  Ub.push_back( ( boxmode && ( side != 1 ) ) ? bscale * Z( rg )
					     : Inf< double >() );
  }
 nvar += n;
 on_all( [ & ]( MasterProblemBlock * m ) {
  m->add_vars( n , co );
  m->set_box( L , Ub );
  if( linpart )
   m->set_linear_part( bvec );
  } );
 }

/*--------------------------------------------------------------------------*/
// -k 512: up to nyvar variables with x_bar_j = 0, as the columns at 0 that
// a generation of variables removes, so that F_k( x_bar ) and every
// linearization error stay as they are; none if no variable is at 0, and
// one at least is left

static void remove_variables( void )
{
 std::vector< int > cand;
 for( int j = 0 ; j < nvar ; ++j )
  if( x_bar[ j ] == 0 )
   cand.push_back( j );
 std::vector< int > out;
 while( ( ! cand.empty() ) && ( int( out.size() ) < nyvar ) &&
	( nvar - int( out.size() ) > 1 ) ) {
  std::uniform_int_distribution< int > ii( 0 , int( cand.size() ) - 1 );
  const int i = ii( rg );
  out.push_back( cand[ i ] );
  cand.erase( cand.begin() + i );
  }
 if( out.empty() )
  return;
 std::sort( out.begin() , out.end() );
 on_all( [ & ]( MasterProblemBlock * m ) {
  m->remove_vars( out.data() , int( out.size() ) );
  } );
 auto drop = [ & ]( auto & v ) {
  if( int( v.size() ) != nvar )
   return;
  for( auto j = out.rbegin() ; j != out.rend() ; ++j )
   v.erase( v.begin() + *j );
  };
 drop( x_bar );
 drop( L );
 drop( Ub );
 drop( bvec );
 drop( born );
 drop( trial );
 for( auto & c : cuts )
  drop( c.g );
 for( auto & fk : facA )
  for( auto & a : fk )
   drop( a );
 nvar -= int( out.size() );
 }

/*--------------------------------------------------------------------------*/
// removes the cuts i with out[ i ] from every master problem, and with
// them the row of a pair of -y that cuts x_bar off whose other row goes;
// the other row of a pair whose row that cuts x_bar off goes stays as a
// vertical row of the data, since it holds at x_bar

static void drop_cuts( std::vector< bool > out )
{
 for( std::size_t i = 0 ; i < cuts.size() ; ++i ) {
  if( ( cuts[ i ].plant < 0 ) || out[ i ] )
   continue;
  bool mate = false;
  for( std::size_t h = 0 ; h < cuts.size() ; ++h )
   if( ( h != i ) && ( cuts[ h ].plant == cuts[ i ].plant ) && ( ! out[ h ] ) )
    mate = true;
  if( mate )
   continue;
  if( cuts[ i ].neg )
   out[ i ] = true;
  else
   cuts[ i ].plant = -1;
  }
 for( int i = int( cuts.size() ) - 1 ; i >= 0 ; --i )
  if( out[ i ] ) {
   const Cut & c = cuts[ i ];
   on_all( [ & ]( MasterProblemBlock * m ) { m->remove_cut( c.k ,
							    c.slot ); } );
   free_slot.push_back( c.slot );
   cuts.erase( cuts.begin() + i );
   }
 }

/*--------------------------------------------------------------------------*/
// -y: with probability pplant, a pair of vertical rows of a random
// component, b + g x <= 0 and b' - g x <= 0, whose sum 0 <= b + b' = - e,
// e > 0, makes the master problem empty, primal infeasible and dual
// unbounded; the first holds at x_bar with the slack of a cut, the second
// cuts it off. While a pair is in, the master stays empty, as the removals
// of a bundle method would seldom hit one of the two rows: in each round
// after, every vertical row is removed with probability 1/2 (with its
// mate if it cuts x_bar off, see drop_cuts()), until the pair is broken
// and the sequence recovers

static int npair = 0;  ///< the pairs of -y so far

static void plant_or_recover( void )
{
 if( planted() ) {
  std::vector< bool > out( cuts.size() , false );
  for( std::size_t i = 0 ; i < cuts.size() ; ++i )
   if( cuts[ i ].vert )
    out[ i ] = ( Z( rg ) < 0.5 );
  drop_cuts( out );
  return;
  }
 if( ( Z( rg ) >= pplant ) || ( free_slot.size() < 2 ) )
  return;
 std::uniform_int_distribution< int > kk( 0 , ncmp - 1 );
 Cut a{};
 a.k = kk( rg );
 a.vert = true;
 a.plant = npair++;
 a.g.resize( nvar );
 for( auto & gj : a.g )
  gj = U( rg );
 a.b = - dot( a.g , x_bar ) - vscale * Z( rg );
 Cut b = a;
 b.neg = true;
 for( auto & gj : b.g )
  gj = - gj;
 b.b = - a.b + vscale * ( 0.1 + Z( rg ) );
 for( Cut * c : { &a , &b } ) {
  c->slot = free_slot.back();
  free_slot.pop_back();
  on_all( [ & ]( MasterProblemBlock * m ) {
   m->add_cut( c->k , c->slot , std::vector< double >( c->g ) , c->b ,
	       true );
   } );
  cuts.push_back( *c );
  }
 }

/*--------------------------------------------------------------------------*/
// the changes of round rnd: each kind of -k every c rounds if -w gives it
// the period c (with -P with probability 1 / c), else with probability q

static void change( Block::Index rnd )
{
 const auto & r = round_opts;
 std::uniform_int_distribution< int > kk( 0 , ncmp - 1 );
 auto happens = [ & ]( Block::Index bit ) {
  if( ! ( r.wchg & bit ) )
   return( false );
  // with -P the period c is a mean one: the change happens with
  // probability 1 / c, so that the changes of the round are all the
  // combinations of them
  if( const auto c = round_period( bit ) )
   return( pmean ? ( Z( rg ) < 1.0 / double( c ) ) : ( rnd + 1 ) % c == 0 );
  return( Z( rg ) < r.p_change );
  };

 // with the sequence of the tester alone, the activity of the cuts at the
 // trial point of the masters just solved
 if( indep )
  count_inactive();

 // the trial step of the masters just solved, at whose trial point the
 // feasibility cuts of -f are built [see new_cut()]: that of the tester,
 // or that of the first Solver; none after a serious step, since the trial
 // point is then the new centre, which is feasible
 std::vector< double > step = indep ? trial : std::vector< double >();
 if( ( ! indep ) && ( ! masters[ 0 ].na ) &&
     ( ( masters[ 0 ].status == Solver::kOK ) ||
       ( masters[ 0 ].status == Solver::kLowPrecision ) ) )
  step = masters[ 0 ].d;
 bool serious = false;

 // the serious step first, since the cuts are built at the centre: to x_bar
 // + d of the first Solver, or with the sequence of the tester alone to a
 // fraction u in [ 0.25 , 1 ] of its trial step
 if( happens( 4 ) &&
     ( indep || ( ( ! masters[ 0 ].na ) &&
		  ( ( masters[ 0 ].status == Solver::kOK ) ||
		    ( masters[ 0 ].status == Solver::kLowPrecision ) ) ) ) ) {
  serious = true;
  double u = indep ? 0.25 + 0.75 * Z( rg ) : 1;
  const auto & mv = indep ? trial : masters[ 0 ].d;
  // with -f, the centre stays in every C_k, as a bundle method makes a
  // serious step only to a feasible point: the move is cut back to 0.5
  // times the largest one in them
  if( fcut )
   for( int k = 0 ; k < ncmp ; ++k )
    for( int h = 0 ; h < fcut ; ++h ) {
     const auto & a = facA[ k ][ h ];
     const double am = dot( a , mv );
     if( am > 0 )
      u = std::min( u , 0.5 * std::max( 0.0 , facB[ k ][ h ] -
						dot( a , x_bar ) ) / am );
     }
  // in the box, which the step of the Solver keeps only to its tolerance
  for( int j = 0 ; j < nvar ; ++j )
   x_bar[ j ] = std::clamp( x_bar[ j ] + u * mv[ j ] , L[ j ] , Ub[ j ] );
  set_values();
  on_all( [ & ]( MasterProblemBlock * m ) { m->set_reference( x_bar , F ); } );
  on_all( set_GLB );
  if( indep )
   trial_step();
  if( level || indep ) {
   new_level();
   on_all( set_lev );
   }
  }

 if( happens( 2 ) )
  for( Block::Index h = 0 ;
       h < ( nrem < 0 ? r.n_change : Block::Index( nrem ) ) ; ++h ) {
   if( cuts.empty() )
    break;
   // every component keeps a diagonal cut, unless the components start
   // empty, and then they may also become empty again
   std::vector< int > diag( ncmp , 0 );
   for( const auto & o : cuts )
    diag[ o.k ] += ! o.vert;
   // with -f, the vertical rows are kept, as BundleSolver keeps them
   // out of base with the trust region and with no stabilization [see
   // intVrtMng], unless the bundle is full
   const bool keepv = fcut && ( ( stab == 3 ) || ( stab == 4 ) ) &&
		      ( ! free_slot.empty() );
   auto removable = [ & ]( const Cut & o ) {
    return( ( ! o.flat ) &&
	    ( o.vert ? ( ! keepv ) : ( ( diag[ o.k ] > 1 ) ||
				       ( ncut == 0 ) ) ) );
    };
   // with -W, an old cut, i.e., one with a zero multiplier in the last
   // wzero solves of the first Solver, with probability pold
   std::vector< int > old;
   if( wzero > 0 )
    for( int o = 0 ; o < int( cuts.size() ) ; ++o )
     if( ( cuts[ o ].zero >= wzero ) && removable( cuts[ o ] ) )
      old.push_back( o );
   int i;
   if( ( ! old.empty() ) && ( Z( rg ) < pold ) ) {
    std::uniform_int_distribution< int > oo( 0 , int( old.size() ) - 1 );
    i = old[ oo( rg ) ];
    }
   else {
    std::uniform_int_distribution< int > ii( 0 , int( cuts.size() ) - 1 );
    i = ii( rg );
    }
   const Cut c = cuts[ i ];
   if( ! removable( c ) )
    continue;
   on_all( [ & ]( MasterProblemBlock * m ) { m->remove_cut( c.k ,
							    c.slot ); } );
   free_slot.push_back( c.slot );
   cuts.erase( cuts.begin() + i );
   }
 // the row of a broken pair of -y that cuts x_bar off goes too
 if( pplant > 0 )
  drop_cuts( std::vector< bool >( cuts.size() , false ) );

 if( happens( 1 ) )
  for( Block::Index h = 0 ;
       h < ( nadd < 0 ? r.n_change : Block::Index( nadd ) ) ; ++h ) {
   if( free_slot.empty() )
    break;
   const Cut c = new_cut( kk( rg ) , serious ? nullptr : &step );
   on_all( [ & ]( MasterProblemBlock * m ) {
    m->add_cut( c.k , c.slot , std::vector< double >( c.g ) , c.b , c.vert );
    } );
   cuts.push_back( c );
   }

 if( happens( 8 ) ) {
  new_t();
  on_all( [ & ]( MasterProblemBlock * m ) { m->set_t( t ); } );
  }

 if( boxmode && happens( 16 ) ) {
  new_box();
  on_all( [ & ]( MasterProblemBlock * m ) { m->set_box( L , Ub ); } );
  }

 if( ( lbmode || glbmode ) && happens( 32 ) ) {
  new_LB();
  on_all( [ & ]( MasterProblemBlock * m ) {
   for( int k = 0 ; k < ncmp ; ++k )
    m->set_LB( k , LB[ k ] );
   set_GLB( m );
   } );
  for( const auto & c : cuts )
   if( c.flat )
    on_all( [ & ]( MasterProblemBlock * m ) {
     m->modify_cut( c.k , c.slot , std::vector< double >( c.g ) , c.b );
     } );
  }

 if( ( level || indep ) && happens( 64 ) ) {
  new_level();
  on_all( set_lev );
  }

 if( linpart && happens( 128 ) ) {
  for( auto & bj : bvec )
   bj = 0.5 * U( rg );
  on_all( [ & ]( MasterProblemBlock * m ) { m->set_linear_part( bvec ); } );
  // in the raw form the bounds on the model have b x_bar
  if( cutoffs ) {
   on_all( set_GLB );
   on_all( set_lev );
   }
  }

 // an empty level set stays empty when the box, the lower bounds or the
 // linear part have moved the lower bound of the model
 if( lev_empty && ( r.wchg & ( 16 | 32 | 128 ) ) ) {
  empty_level();
  on_all( set_lev );
  }

 if( happens( 256 ) )
  add_variables();
 if( happens( 512 ) )
  remove_variables();

 // with -y, a pair of vertical rows that empties the master, or the
 // recovery from one
 if( indep && ( pplant > 0 ) )
  plant_or_recover();

 // with the sequence of the tester alone, the trial step of the masters
 // about to be solved, and a level that a point is known to satisfy, d =
 // 0 or the trial step, else lifted to the model at the latter
 if( indep ) {
  trial_step();
  if( ! lev_empty ) {
   const double m0 = model_at( std::vector< double >( nvar , 0 ) );
   const double mt = model_at( trial );
   if( lev < std::min( m0 , mt ) ) {
    lev = ( mt < m0 ) ? mt : above_centre( m0 , Z( rg ) );
    on_all( set_lev );
    }
   }
  }
 }

/*--------------------------------------------------------------------------*/
// the model m( x ) at x = x_bar + d, out of the data of the tester, i.e.,
// max( GLB , b d + sum_k max( LB_k , max_i b_i + g_i x ) ), the max
// including F_k( x_bar ) for a fictitious bound; if viol, also the largest
// violation by x of a vertical row and of the box, added to *viol

static double model_at( const std::vector< double > & d , double * viol )
{
 std::vector< double > x( x_bar );
 double v = 0;
 for( int j = 0 ; j < nvar ; ++j ) {
  x[ j ] += d[ j ];
  v += bvec[ j ] * d[ j ];
  if( viol )
   *viol = std::max( { *viol , L[ j ] - x[ j ] , x[ j ] - Ub[ j ] } );
  }
 // the fictitious bound v^k >= 0 is F_k( x_bar ) in the frame of the data
 std::vector< double > m( LB );
 for( int k = 0 ; k < ncmp ; ++k )
  if( wants_fict( k ) )
   m[ k ] = std::max( m[ k ] , F[ k ] );
 for( const auto & c : cuts ) {
  const double r = c.b + dot( c.g , x );
  if( c.vert ) {
   if( viol )
    *viol = std::max( *viol , r );
   }
  else
   m[ c.k ] = std::max( m[ c.k ] , r );
  }
 for( double mk : m )
  v += mk;
 // the global lower bound is on the whole model, the linear part included
 if( glbmode )
  v = std::max( v , GLB );
 return( v );
 }

/*--------------------------------------------------------------------------*/
// the value of the master problem at the step d, out of the data of the
// tester and not of the Solver: the model m( x ) of model_at() plus
// || d ||^2 / 2 t with the proximal term, the model alone with the trust
// region, || d ||^2 / 2 alone with the level; and the largest violation by
// x of a vertical row, of the box and of the trust region, relative to the
// largest | x_j | (and 1), or of the level m( x ) <= lev, relative to
// | lev | (and 1)

static double value_of( const std::vector< double > & d , double & viol )
{
 const double v = model_at( d , &viol );
 double dd = 0 , xn = 1;
 for( int j = 0 ; j < nvar ; ++j ) {
  dd += d[ j ] * d[ j ];
  xn = std::max( xn , std::abs( x_bar[ j ] + d[ j ] ) );
  }
 if( stab == MasterProblemBlock::kTrustRegion )
  for( double dj : d )
   viol = std::max( viol , std::abs( dj ) - t );
 viol /= xn;  // relative to the size of x
 if( level )
  viol = std::max( viol , ( v - lev ) / std::max( 1.0 , std::abs( lev ) ) );
 switch( stab ) {
  case( MasterProblemBlock::kLevel ):
   return( dd / 2 );
  case( MasterProblemBlock::kNone ):
  case( MasterProblemBlock::kTrustRegion ):
   return( v );
  default:
   return( v + dd / ( 2 * t ) );
  }
 }

/*--------------------------------------------------------------------------*/
// a Solver of the master m that has returned kCutOff, with C the value at
// the centre in the frame of the tester, off the one of the Objective less
// that of the tester: either get_ub() has reached dblLwCutOff, and the d of
// the Solver has that value, is feasible and is not better than the
// optimum, or get_lb() has reached dblUpCutOff, and the optimum is not
// below the cutoff nor get_lb()

static bool check_cutoff( const Master & m , double C , double off )
{
 const auto & ref = masters[ 0 ];
 auto slv = m.mpb->get_registered_solvers().front();
 const double lw = slv->get_dbl_par( Solver::dblLwCutOff );
 const double up = slv->get_dbl_par( Solver::dblUpCutOff );
 auto tol = []( double v ) {
  return( vtol * std::max( 1.0 , std::abs( v ) ) );
  };
 const bool rok = ( ! ref.na ) && ( ref.status == Solver::kOK );
 bool same = true;

 // the cutoff of -i is C - eps in the frame of the Objective
 if( rok && std::isfinite( lw ) &&
     ( std::abs( lw - ( C - impr + off ) ) > tol( lw ) ) ) {
  cout << " (dblLwCutOff " << lw << " != C - eps " << C - impr + off << ")";
  same = false;
  }

 if( std::isfinite( lw ) && ( m.ub <= lw + tol( lw ) ) ) {
  cout << " cutoff at ub " << setprecision( 10 ) << m.ub;
  if( m.d.empty() ) {
   cout << " (no solution)";
   return( false );
   }
  if( m.viol > dtol ) {
   cout << " (violation " << m.viol << ")";
   same = false;
   }
  if( rok ) {
   if( std::abs( m.value + off - m.ub ) > tol( m.ub ) ) {
    cout << " (the value of d is " << m.value + off << ")";
    same = false;
    }
   if( m.value < ref.value - tol( ref.value ) ) {
    cout << " (below the optimum " << ref.value << ")";
    same = false;
    }
   }
  return( same );
  }

 if( std::isfinite( up ) && ( m.lb >= up - tol( up ) ) ) {
  cout << " cutoff at lb " << setprecision( 10 ) << m.lb;
  if( rok && ( ( ref.ub < up - tol( up ) ) ||
	       ( m.lb > ref.ub + tol( ref.ub ) ) ) ) {
   cout << " (above the optimum " << ref.ub << ")";
   same = false;
   }
  return( same );
  }

 cout << " cutoff at neither (lb " << m.lb << ", ub " << m.ub << ")";
 return( false );
 }

/*--------------------------------------------------------------------------*/
// what a master problem solved to optimality gives to a bundle method: v*,
// Sigma*, || z* ||^2, the mass of the rows, the step scale t~ and Delta* =
// Sigma* + D*( z* ), at t~ under the quadratic stabilizations and at t
// if the master is linear [see MasterProblemBlock::get_step_scale()]; false
// if the master gives no aggregate (a pure level one with no mass on the
// level row, a component with no diagonal row)

struct Quantities
{
 double v , sigma , nz2 , mass , ts , D;
 };

static bool quantities( MasterProblemBlock * mpb , Quantities & q )
{
 const bool tr = linear_master();
 try {
  if( mpb->uses_pure_level_aggregation() && ( ! mpb->aggregate_is_valid() ) )
   return( false );
  q.v = mpb->get_FiBLambda();
  if( ! std::isfinite( q.v ) )
   return( false );
  q.sigma = mpb->get_aggregated_alpha();
  q.nz2 = mpb->get_dual_norm_squared();
  q.mass = mpb->aggregate_mass();
  q.ts = mpb->get_step_scale();
  q.D = mpb->get_conjugate_stabilization( tr ? t : q.ts );
  }
 catch( const std::exception & ) {
  return( false );
  }
 return( std::isfinite( q.sigma ) && std::isfinite( q.D ) &&
	 ( tr || ( ( q.ts > 0 ) && std::isfinite( q.ts ) ) ) );
 }

/*--------------------------------------------------------------------------*/
// the vertical rows of each component of the master are those of the data,
// one by one [see MasterProblemBlock::get_vertical_count( int )] and in all

static std::string check_vertical_count( const Master & m )
{
 std::vector< int > nv( ncmp , 0 );
 for( const auto & c : cuts )
  if( c.vert )
   ++nv[ c.k ];
 int tot = 0;
 std::string why;
 for( int k = 0 ; k < ncmp ; ++k ) {
  tot += nv[ k ];
  if( m.mpb->get_vertical_count( k ) != nv[ k ] )
   why += ", " + std::to_string( m.mpb->get_vertical_count( k ) ) +
          " vertical rows of component " + std::to_string( k ) +
          " instead of " + std::to_string( nv[ k ] );
  }
 if( m.mpb->get_vertical_count() != tot )
  why += ", " + std::to_string( m.mpb->get_vertical_count() ) +
         " vertical rows instead of " + std::to_string( tot );
 return( why );
 }

/*--------------------------------------------------------------------------*/
// the identities of the proximal master with the step scale t~ of -p: d* =
// - t~ z* and - v* = Sigma* + 2 D*_{t~}( z* ) under the quadratic
// stabilizations, - v* = Sigma* + D*_t( z* ) if the master is linear, and
// 0 <= Delta* <= - v*; what does not hold, empty if all of them do

static std::string check_step( const Master & m )
{
 Quantities q;
 if( ! quantities( m.mpb , q ) )
  return( "" );
 const bool tr = linear_master();
 std::string why;
 if( ! tr ) {
  const auto z = m.mpb->get_z_vector();
  double dz = 0 , dn = 0;
  for( int j = 0 ; j < std::min( int( z.size() ) , int( m.d.size() ) ) ;
       ++j ) {
   dz = std::max( dz , std::abs( m.d[ j ] + q.ts * z[ j ] ) );
   dn = std::max( dn , std::abs( m.d[ j ] ) );
   }
  if( dz > dtol * std::max( { 1.0 , dn , t } ) )
   why += " |d + t~ z| = " + std::to_string( dz );
  }
 const double vt = vtol * std::max( { 1.0 , std::abs( q.v ) ,
				      std::abs( q.sigma ) , q.D } );
 const double gap = - q.v - q.sigma - ( tr ? 1 : 2 ) * q.D;
 if( std::abs( gap ) > vt )
  why += " - v* - Sigma* - " + std::string( tr ? "" : "2 " ) + "D* = " +
	 std::to_string( gap );
 const double delta = q.sigma + q.D;
 if( ( delta < - vt ) || ( delta > - q.v + vt ) )
  why += " Delta* = " + std::to_string( delta ) + " not in [ 0 , " +
	 std::to_string( - q.v ) + " ]";
 return( why );
 }

/*--------------------------------------------------------------------------*/
// the quantities of the two forms of the first Solver of -p, v* and Delta*
// alone if the master is linear, as d* need not be unique; what differs,
// empty if nothing does

static std::string compare_forms( const Master & a , const Master & b )
{
 Quantities qa , qb;
 if( ( ! quantities( a.mpb , qa ) ) || ( ! quantities( b.mpb , qb ) ) )
  return( "" );
 const bool tr = linear_master();
 std::string why;
 auto cmp = [ & ]( const char * what , double x , double y ) {
  if( std::abs( x - y ) > vtol * std::max( { 1.0 , std::abs( qa.v ) ,
					     std::abs( x ) , std::abs( y ) } ) )
   why += std::string( " " ) + what + " " + std::to_string( x ) + " != " +
	  std::to_string( y );
  };
 cmp( "v*" , qa.v , qb.v );
 cmp( "Delta*" , qa.sigma + qa.D , qb.sigma + qb.D );
 if( ! tr ) {
  cmp( "Sigma*" , qa.sigma , qb.sigma );
  cmp( "||z*||^2" , qa.nz2 , qb.nz2 );
  cmp( "mass" , qa.mass , qb.mass );
  cmp( "t~" , qa.ts , qb.ts );
  }
 return( why );
 }

/*--------------------------------------------------------------------------*/
// solves the master problem of m and has the solution written in it: the
// status is that of compute(), save that kError is returned if there is no
// (feasible) solution where there should be one. With kCutOff there may be
// none, if the Solver has been stopped by its bound

static int solve_one( const Master & m )
{
 auto slv = m.mpb->get_registered_solvers().front();
 const int rc = slv->compute();
 if( ( rc != Solver::kOK ) && ( rc != Solver::kLowPrecision ) &&
     ( rc != Solver::kCutOff ) )
  return( rc );

 if( ( ! slv->has_var_solution() ) || ( ! slv->is_var_feasible() ) )
  return( rc == Solver::kCutOff ? rc : int( Solver::kError ) );

 try {
  slv->get_var_solution( nullptr );
  if( m.mpb->needs_dual_solution() )
   if( auto cda = dynamic_cast< CDASolver * >( slv ) )
    cda->get_dual_solution( nullptr );
  }
 catch( const std::runtime_error & ) {
  return( Solver::kError );
  }

 return( rc );
 }

/*--------------------------------------------------------------------------*/
// the cutoff of -i of the master m, with C the sum of the F_k( x_bar ): the
// value of the function at the centre less eps, in the frame of the
// Objective, which is that of the function in the primal form alone; the
// level master and the one with no stabilization have none

static double improvement_cutoff( const Master & m , double C )
{
 if( std::isfinite( impr ) &&
     ( ( stab == MasterProblemBlock::kProximal ) ||
       ( stab == MasterProblemBlock::kTrustRegion ) ) ) {
  const double shift = m.mpb->get_objective_shift();
  if( ! std::isnan( shift ) )
   return( dot( bvec , x_bar ) + C + shift - impr );
  }

 return( - Inf< double >() );
 }

/*--------------------------------------------------------------------------*/
// with -W, the count of the consecutive solves in which the first Solver
// gives each cut a zero multiplier, i.e., one not above 1e-9 times the
// largest one (and 1), if it has solved the master to optimality

static void count_zeros( void )
{
 const auto & ref = masters[ 0 ];
 if( ( wzero <= 0 ) || ref.na ||
     ( ( ref.status != Solver::kOK ) &&
       ( ref.status != Solver::kLowPrecision ) ) )
  return;
 std::vector< double > th( cuts.size() );
 double big = 1;
 try {
  for( std::size_t i = 0 ; i < cuts.size() ; ++i ) {
   th[ i ] = std::abs( ref.mpb->get_theta( cuts[ i ].k , cuts[ i ].slot ) );
   big = std::max( big , th[ i ] );
   }
  }
 catch( const std::exception & ) {
  return;  // no multipliers: the counts stay
  }
 for( std::size_t i = 0 ; i < cuts.size() ; ++i )
  cuts[ i ].zero = ( th[ i ] <= 1e-9 * big ) ? cuts[ i ].zero + 1 : 0;
 }

/*--------------------------------------------------------------------------*/
// with -X, after round rnd: each Solver but the first whose mean time of
// the re-solves is more than dropf times the least one (and a
// microsecond) is left out from then on

static void drop_slow( Block::Index rnd )
{
 if( ( droprnd <= 0 ) || ( rnd + 1 < Block::Index( droprnd ) ) )
  return;
 auto mean = []( const Master & m ) {
  return( ( m.secs - m.first ) / ( m.nsolve - 1 ) );
  };
 auto active = []( const Master & m ) {
  return( ( ! m.na ) && ( m.dropped < 0 ) && ( m.nsolve > 1 ) );
  };
 double best = Inf< double >();
 for( const auto & m : masters )
  if( active( m ) )
   best = std::min( best , mean( m ) );
 if( ! std::isfinite( best ) )
  return;
 best = std::max( best , 1e-6 );
 for( auto & m : masters )
  if( ( ( cmpmode == 0 ) || ( &m != &masters[ 0 ] ) ) && active( m ) &&
      ( mean( m ) > dropf * best ) ) {
   m.dropped = int( rnd );
   cout << m.name << " dropped: mean re-solve " << mean( m ) << " s > "
	<< dropf << " x " << best << " s" << endl;
   }
 }

/*--------------------------------------------------------------------------*/
// with -C 0 or 2, the check of the master m by itself, with no other
// Solver: the status against the one known by construction, since every
// master has a point (d = 0, or the trial step with a level) unless the
// level set has been made empty (-I) or a pair of vertical rows of -y is
// in it, which is then kInfeasible in the primal form and kUnbounded in
// the dual one (or a status that tells nothing, kStopIter or an error, as
// with -C 1), so that all the Solver must give the same verdict; and, for
// a solution, the
// certificate out of the data of the tester and of the multipliers that the
// Solver has written in its master, i.e., theta of the rows, gamma_k of
// the bounds of the components, lambda, r of the global lower bound and
// omega of the level: with c = lambda b + sum_i theta_i g_i, the dual value
// \f[
//   D = \sum_i \theta_i ( b_i + g_i \bar{x} ) + \sum_k \gamma_k LB_k +
//       r \, GLB - \omega \, lev + \min_{ d \in X } c d + s( d ) \; ,
// \f]
// X the box (and the trust region) and s the stabilization, || d ||^2 /
// 2 t, || d ||^2 / 2 for the level, 0 if the master is linear, a separable
// minimum in closed form; the gap ( P - D ) / max( 1 , | P | , | D | ),
// P the value of d of value_of(), and the dual feasibility, i.e., the
// negative multipliers, the residuals of sum_i theta_i + gamma_k = lambda
// over the diagonal rows of each component and of lambda + r - omega = 1
// (0 for the level), and | c_j | on an unbounded side of a linear master,
// relative to max( 1 , lambda + r + omega ), must be within certbar;
// false if the check fails, why saying what

static bool self_check( Master & m , bool ok , std::string & why )
{
 if( empty_master() ) {
  ++m.nempty;
  if( ok ) {
   why = "a solution of an empty master";
   ++m.nfail;
   return( false );
   }
  const int want = m.dual ? Solver::kUnbounded : Solver::kInfeasible;
  if( m.status == want ) {
   ++m.ntold;
   return( true );
   }
  if( ( m.status == Solver::kStopIter ) || ( m.status >= Solver::kError ) ) {
   why = "infeasibility not told";
   ++m.nuntold;
   return( true );
   }
  why = "status " + std::to_string( m.status ) + " of an empty master";
  ++m.nfail;
  return( false );
  }
 if( ! ok ) {
  why = "no solution of a master that has one";
  ++m.nfail;
  return( false );
  }

 ++m.ncert;
 auto slv = m.mpb->get_registered_solvers().front();
 // the multipliers of the primal master are the dual solution, written
 // here after the time of the solve; those of the dual one are its
 // variables
 bool dual = m.dual;
 if( ! dual )
  if( auto cda = dynamic_cast< CDASolver * >( slv ) )
   try {
    if( cda->has_dual_solution() ) {
     cda->get_dual_solution( nullptr );
     dual = true;
     }
    }
   catch( const std::exception & ) {}
 double gap = 0 , fd = 0;
 if( dual ) {
  const auto * mpb = m.mpb;
  const double lam = mpb->get_lambda();
  const double r = glbmode ? mpb->get_r() : 0;
  const double om = level ? mpb->get_level_multiplier() : 0;
  double cst = 0 , neg = std::max( { 0.0 , - lam , - r , - om } ) , res = 0;
  std::vector< double > c( nvar ) , dm( ncmp , 0 );
  for( int j = 0 ; j < nvar ; ++j )
   c[ j ] = lam * bvec[ j ];
  for( const auto & ct : cuts ) {
   const double th = mpb->get_theta( ct.k , ct.slot );
   neg = std::max( neg , - th );
   cst += th * ( ct.b + dot( ct.g , x_bar ) );
   for( int j = 0 ; j < nvar ; ++j )
    c[ j ] += th * ct.g[ j ];
   if( ! ct.vert )
    dm[ ct.k ] += th;
   }
  for( int k = 0 ; k < ncmp ; ++k ) {
   const double lbk = wants_fict( k ) ? F[ k ] : LB[ k ];
   const double gam = std::isfinite( lbk ) ? mpb->get_gamma( k ) : 0.0;
   neg = std::max( neg , - gam );
   if( std::isfinite( lbk ) )
    cst += gam * lbk;
   res = std::max( res , std::abs( dm[ k ] + gam - lam ) );
   }
 res = std::max( res , std::abs( lam + r - om -
				 ( stab == MasterProblemBlock::kLevel ? 0
								      : 1 ) ) );
  if( glbmode )
   cst += r * GLB;
  if( level )
   cst -= om * lev;
  double D = cst , dinf = 0;
  for( int j = 0 ; j < nvar ; ++j ) {
   double lo = L[ j ] - x_bar[ j ] , hi = Ub[ j ] - x_bar[ j ];
   if( stab == MasterProblemBlock::kTrustRegion ) {
    lo = std::max( lo , - t );
    hi = std::min( hi , t );
    }
   switch( stab ) {
    case( MasterProblemBlock::kLevel ): {
     const double dj = std::clamp( - c[ j ] , lo , hi );
     D += c[ j ] * dj + dj * dj / 2;
     break;
     }
    case( MasterProblemBlock::kNone ):
    case( MasterProblemBlock::kTrustRegion ): {
     const double bj = ( c[ j ] > 0 ) ? lo : hi;
     if( c[ j ] == 0 )
      break;
     if( std::isfinite( bj ) )
      D += c[ j ] * bj;
     else
      dinf = std::max( dinf , std::abs( c[ j ] ) );
     break;
     }
    default: {
     const double dj = std::clamp( - t * c[ j ] , lo , hi );
     D += c[ j ] * dj + dj * dj / ( 2 * t );
     }
    }
   }
  fd = std::max( { neg , res , dinf } ) /
       std::max( 1.0 , std::abs( lam ) + std::abs( r ) + std::abs( om ) );
  gap = ( m.value - D ) / std::max( { 1.0 , std::abs( m.value ) ,
				       std::abs( D ) } );
  }
 else
  ++m.nodual;
 const double e = std::max( { std::abs( gap ) , fd , m.viol } );
 m.wgap = std::max( m.wgap , std::abs( gap ) );
 m.wfeas = std::max( { m.wfeas , fd , m.viol } );
 ++m.hist[ ( e > 0 ) ? std::clamp( int( std::floor( - std::log10( e ) ) ) ,
				   0 , 16 )
		     : 16 ];
 if( ( std::abs( gap ) <= certbar ) && ( fd <= certbar ) )
  return( true );
 std::ostringstream o;
 o << "certificate: gap " << gap << " dual feasibility " << fd;
 why = o.str();
 ++m.nfail;
 return( false );
 }

/*--------------------------------------------------------------------------*/
// solves all the master problems of round rnd (-1 the start), compares
// them with the first one with -C 1 or 2 and checks each by itself with
// -C 0 or 2

static bool solve( int rnd )
{
 const auto what = rnd < 0 ? "start" : "round " + std::to_string( rnd );
 sync_fict();
 // C of the cutoffs, in the frame of the tester: F_k( x_bar ) is the model
 // at x_bar; that of the Objective is off away [see off below]
 double C = 0;
 for( double fk : F )
  C += fk;
 double off = 0;
 for( auto & m : masters ) {
  if( m.na || ( m.dropped >= 0 ) )
   continue;
  auto slv = m.mpb->get_registered_solvers().front();
  // the upper cutoff, once the first Solver has given the frame of the
  // Objective
  if( ( &m != &masters[ 0 ] ) && std::isfinite( upcut ) )
   slv->set_par( Solver::dblUpCutOff , ( masters[ 0 ].status == Solver::kOK )
		 ? C - upcut + off : Inf< double >() );
  // the lower one, which moves with the centre and the stabilization
  if( m.cut )
   slv->set_par( Solver::dblLwCutOff , improvement_cutoff( m , C ) );
  m.thrown.clear();
  auto milp = dynamic_cast< MILPSolver * >( slv );
  try {
   // the phases of a :MILPSolver before the solve
   std::array< double , MILPSolver::e_last_phase > ph{};
   for( int k = 0 ; milp && ( k < MILPSolver::e_last_phase ) ; ++k )
    ph[ k ] = milp->get_phase_time( MILPSolver::phase_type( k ) );
   const auto start = std::chrono::steady_clock::now();
   m.status = solve_one( m );
   m.last = std::chrono::duration< double >( std::chrono::steady_clock::now() -
					     start )
	      .count();
   m.secs += m.last;
   if( ! m.nsolve++ )
    m.first = m.last;
   for( int k = 0 ; milp && ( k < MILPSolver::e_last_phase ) ; ++k )
    m.phase[ k ] += milp->get_phase_time( MILPSolver::phase_type( k ) ) -
		    ph[ k ];
   // the time of the routine of the library that solves, or all of it if
   // the Solver does not tell it
   m.tlib += milp ? milp->get_phase_time( MILPSolver::ePhaseSolve ) -
		      ph[ MILPSolver::ePhaseSolve ]
		  : m.last;
   }
  catch( const std::invalid_argument & e ) {
   m.na = true;
   if( verbosity_level > 0 )
    cout << m.name << " n.a.: " << e.what() << endl;
   continue;
   }
  // any other exception is a failure of the Solver, not of the tester,
  // which goes on with the others
  catch( const std::exception & e ) {
   m.thrown = e.what();
   m.status = Solver::kError;
   }
  const bool ok =
    ( m.status == Solver::kOK ) || ( m.status == Solver::kLowPrecision );
  // at kCutOff the d of the Solver, if it has one
  const bool pt = ok || ( ( m.status == Solver::kCutOff ) &&
			  slv->has_var_solution() );
  m.d = pt ? m.mpb->get_d_vector() : std::vector< double >();
  m.viol = 0;
  m.value = pt ? value_of( m.d , m.viol ) : std::nan( "" );
  m.lb = slv->get_lb();
  m.ub = slv->get_ub();
  if( ( &m == &masters[ 0 ] ) && ( m.status == Solver::kOK ) )
   off = m.ub - m.value;
  }

 const auto & ref = masters[ 0 ];
 const bool rok = ( ! ref.na ) && ( ( ref.status == Solver::kOK ) ||
				    ( ref.status == Solver::kLowPrecision ) );
 bool AllPassed = true;
 std::string verdict;
 if( ! indep )
  count_zeros();
 // the masters of the sequence of the tester, the empty ones and those
 // whose trial step is zero
 if( indep ) {
  ++nseq;
  nelev += level && lev_empty;
  neplant += planted();
  nztrial += std::all_of( trial.begin() , trial.end() ,
			  []( double x ) { return( x == 0 ); } );
  nfacrow += std::count_if( cuts.begin() , cuts.end() ,
			    []( const Cut & c ) { return( c.fac >= 0 ); } );
  }

 cout << what << ":";
 for( auto & m : masters ) {
  cout << " " << m.name << " = ";
  if( m.na ) {
   cout << "n.a.";
   continue;
   }
  if( m.dropped >= 0 ) {
   cout << "dropped";
   continue;
   }
  if( ! m.thrown.empty() ) {
   cout << "exception (" << m.thrown << ")";
   m.nfail += indep;
   verdict += " KO";
   AllPassed = false;
   continue;
   }
  const bool ok =
    ( m.status == Solver::kOK ) || ( m.status == Solver::kLowPrecision );
  if( ok )
   cout << setprecision( 10 ) << m.value;
  else
   cout << "status " << m.status;
  if( ok && ( m.viol > dtol ) )
   cout << " (violation " << m.viol << ")";
  bool same = ( ! ok ) || ( m.viol <= dtol );
  if( indep ) {
   std::string why;
   same = self_check( m , ok , why ) && same;
   if( ! why.empty() )
    cout << " (" << why << ")";
   }
  if( ( &m != &ref ) && ( m.status == Solver::kCutOff ) ) {
   same = check_cutoff( m , C , off );
   verdict += same ? " OK" : " KO";
   AllPassed &= same;
   continue;
   }
  // with -C 0 each master is checked as the first one is
  if( ( &m == &ref ) || ( cmpmode == 0 ) ) {
   if( pform && ok ) {
    const auto why = check_step( m );
    if( ! why.empty() ) {
     cout << " (" << why.substr( 1 ) << ")";
     same = false;
     }
    }
   if( const auto why = check_vertical_count( m ) ; ! why.empty() ) {
    cout << " (" << why.substr( 2 ) << ")";
    same = false;
    }
   if( ! same )
    verdict += " KO";
   else if( cmpmode == 0 )
    verdict += " OK";
   AllPassed &= same;
   continue;
   }
  // a master with no solution that the Solver cannot tell so
  const bool untold = ( ! ok ) && ( ( ref.status == Solver::kInfeasible ) ||
				    ( ref.status == Solver::kUnbounded ) ) &&
		      ( ( m.status == Solver::kStopIter ) ||
			( m.status >= Solver::kError ) );
  if( untold )
   cout << " (infeasibility not told)";
  // an empty level set is an infeasible primal master and an unbounded
  // dual one
  const bool swapped = ( other_form >= 0 ) &&
		       ( &m == &masters[ other_form ] ) &&
		       ( ( ( m.status == Solver::kInfeasible ) &&
			   ( ref.status == Solver::kUnbounded ) ) ||
			 ( ( m.status == Solver::kUnbounded ) &&
			   ( ref.status == Solver::kInfeasible ) ) );
  same = same && ( ok == rok ) &&
	 ( ok || ( m.status == ref.status ) || untold || swapped );
  if( same && ok ) {
   // the value of the level master is || d ||^2 / 2, a function of d
   // alone, which is compared below to its own tolerance
   // the accuracy of a Solver is relative to the value of the Objective,
   // which differs from that of the tester by off, and can be larger
   if( stab != MasterProblemBlock::kLevel )
    same = std::abs( m.value - ref.value ) <=
	   vtol * std::max( { 1.0 , std::abs( ref.value ) ,
			      std::isfinite( ref.ub ) ? std::abs( ref.ub )
						      : 0.0 } );
   // in the frame of the Objective, get_ub() too
   if( cutoffs && ( stab != MasterProblemBlock::kLevel ) &&
       ( std::abs( m.ub - ref.ub ) >
	 vtol * std::max( 1.0 , std::abs( ref.ub ) ) ) ) {
    cout << " (get_ub() " << m.ub << " != " << ref.ub << ")";
    same = false;
    }
   double dd = 0 , dn = 0;
   for( int j = 0 ; j < nvar ; ++j ) {
    dd = std::max( dd , std::abs( m.d[ j ] - ref.d[ j ] ) );
    dn = std::max( dn , std::abs( ref.d[ j ] ) );
    }
   // d = - t z*, and z* is as accurate as the Solver: the error on d is
   // measured against t as well, as for the closed form below; a linear
   // master may have many optimal d
   if( ! linear_master() )
    same = same && ( dd <= dtol * std::max( { 1.0 , dn , t } ) );
   if( ! same )
    cout << " (|d - d_ref| = " << dd << ")";
   }
  if( pform && ok ) {
   auto why = check_step( m );
   if( ( other_form >= 0 ) && ( &m == &masters[ other_form ] ) && rok )
    why += compare_forms( ref , m );
   if( ! why.empty() ) {
    cout << " (" << why.substr( 1 ) << ")";
    same = false;
    }
   }
  verdict += same ? " OK" : " KO";
  AllPassed &= same;
  }
 // with no cuts at all and the proximal term alone, the step is known in
 // closed form: with the global lower bound the model is that bound alone
 // and d = 0, otherwise the stabilization alone gives the projection of
 // - t b on the box
 if( cuts.empty() && ( stab == MasterProblemBlock::kProximal ) &&
     ( ! lbmode ) )
  for( const auto & m : masters ) {
   if( m.na || ( m.dropped >= 0 ) ||
       ( ( m.status != Solver::kOK ) &&
	 ( m.status != Solver::kLowPrecision ) ) )
    continue;
   double dd = 0;
   for( int j = 0 ; j < nvar ; ++j ) {
    double dj = glbmode ? 0 : - t * bvec[ j ];
    // the variables of -k 256 have a lower bound with no box
    if( boxmode || ( ! born.empty() ) )
     dj = std::min( std::max( dj , L[ j ] - x_bar[ j ] ) ,
		    Ub[ j ] - x_bar[ j ] );
    dd = std::max( dd , std::abs( m.d[ j ] - dj ) );
    }
   if( dd > dtol * std::max( 1.0 , t ) ) {
    verdict += " " + m.name + " d is not the closed form";
    AllPassed = false;
    }
   }
 cout << " ->" << ( verdict.empty() ? " nothing to compare" : verdict )
      << endl;
 // with -v 3, a line "time <round> <Solver> <s> <status>" for each solve
 // and one "bundle <round> <cuts> <old>", the cuts of the master problem
 // and those of them that are old for -W, the round being -1 at the start
 if( verbosity_level > 2 ) {
  for( const auto & m : masters )
   if( ( ! m.na ) && ( m.dropped < 0 ) )
    cout << "time " << rnd << " " << m.name << " " << m.last << " " << m.status
	 << endl;
  const auto old =
    std::count_if( cuts.begin() , cuts.end() , []( const Cut & c ) {
     return( ( wzero > 0 ) && ( c.zero >= wzero ) );
     } );
  cout << "bundle " << rnd << " " << cuts.size() << " " << old;
  // with the sequence of the tester alone, its digest: the variables, t,
  // the level, | x_bar |_1, the sum of the constants of the cuts and the
  // trial step, the same for every Solver and every stabilization
  if( indep ) {
   double xs = 0 , bs = 0 , ts = 0;
   for( int j = 0 ; j < nvar ; ++j ) {
    xs += std::abs( x_bar[ j ] );
    ts += std::abs( trial[ j ] );
    }
   for( const auto & c : cuts )
    bs += c.b;
   cout << " seq " << nvar << " " << setprecision( 12 ) << t << " "
	<< ( lev_empty ? -Inf< double >() : lev ) << " " << xs << " " << bs
	<< " " << ts;
   }
  cout << endl;
  }
 return( AllPassed );
 }

/*--------------------------------------------------------------------------*/

static bool process_specific_arg( int opt )
{
 if( process_round_option( opt ) )
  return( true );
 switch( opt ) {
  case( 'N' ):
   Str2Sthg( optarg , nvar );
   return( true );
  case( 'd' ):
   Str2Sthg( optarg , dualmode );
   return( true );
  case( 'g' ):
   Str2Sthg( optarg , glbmode );
   return( true );
  case( 'K' ):
   Str2Sthg( optarg , ncmp );
   return( true );
  case( 'M' ):
   Str2Sthg( optarg , ncut );
   return( true );
  case( 'V' ):
   Str2Sthg( optarg , pvert );
   return( true );
  case( 'L' ):
   Str2Sthg( optarg , lbmode );
   return( true );
  case( 's' ):
   Str2Sthg( optarg , stab );
   return( true );
  case( 'l' ): {
   int l = 0;
   Str2Sthg( optarg , l );
   stab = l ? MasterProblemBlock::kDoublyStabilized
	    : MasterProblemBlock::kProximal;
   return( true );
   }
  case( 'x' ):
   Str2Sthg( optarg , boxmode );
   return( true );
  case( 'b' ):
   Str2Sthg( optarg , linpart );
   return( true );
  case( 'r' ):
   Str2Sthg( optarg , xref );
   return( true );
  case( 'a' ):
   Str2Sthg( optarg , aref );
   return( true );
  case( 'i' ):
   Str2Sthg( optarg , impr );
   cutoffs = true;
   return( true );
  case( 'u' ):
   Str2Sthg( optarg , upcut );
   cutoffs = true;
   return( true );
  case( 't' ):
   Str2Sthg( optarg , tmin );
   return( true );
  case( 'T' ):
   Str2Sthg( optarg , tmax );
   return( true );
  case( 'I' ):
   Str2Sthg( optarg , pinf );
   return( true );
  case( 'p' ):
   Str2Sthg( optarg , pform );
   return( true );
  case( 'A' ):
   Str2Sthg( optarg , nadd );
   return( true );
  case( 'R' ):
   Str2Sthg( optarg , nrem );
   return( true );
  case( 'B' ):
   Str2Sthg( optarg , maxcut );
   return( true );
  case( 'W' ):
   Str2Sthg( optarg , wzero );
   return( true );
  case( 'O' ):
   Str2Sthg( optarg , pold );
   return( true );
  case( 'X' ):
   Str2Sthg( optarg , droprnd );
   return( true );
  case( 'F' ):
   Str2Sthg( optarg , dropf );
   return( true );
  case( 'C' ):
   Str2Sthg( optarg , cmpmode );
   return( true );
  case( 'G' ):
   Str2Sthg( optarg , certbar );
   return( true );
  case( 'Y' ):
   Str2Sthg( optarg , nyvar );
   return( true );
  case( 'z' ):
   Str2Sthg( optarg , vscale );
   return( true );
  case( 'Z' ):
   Str2Sthg( optarg , bscale );
   return( true );
  case( 'P' ):
   Str2Sthg( optarg , pmean );
   return( true );
  case( 'y' ):
   Str2Sthg( optarg , pplant );
   return( true );
  case( 'f' ):
   Str2Sthg( optarg , fcut );
   return( true );
  case( 'o' ): {
   // i[-j][,i[-j]...], 1-based positions
   std::istringstream in( optarg );
   std::string item;
   while( std::getline( in , item , ',' ) ) {
    const auto dash = item.find( '-' );
    const int i = std::atoi( item.substr( 0 , dash ).c_str() );
    const int j = ( dash == std::string::npos )
		  ? i : std::atoi( item.substr( dash + 1 ).c_str() );
    if( ( i < 1 ) || ( j < i ) ) {
     cerr << "error: -o wants i[-j][,i[-j]...] with 1 <= i <= j" << endl;
     std::exit( 1 );
     }
    for( int h = i ; h <= j ; ++h )
     only.push_back( h - 1 );
    }
   return( true );
   }
  default:
   return( false );
  }
 }

/*--------------------------------------------------------------------------*/
/*-------------------------------- main() ----------------------------------*/
/*--------------------------------------------------------------------------*/

int main( int argc , char ** argv )
{
 std::set_terminate( smspp_terminate );

 docopt_desc = "SMS++ Solver of a MasterProblemBlock test.\n";
 filename_optional = true;
 // no BlockConfig is read here, and the checks take no tolerance nor
 // relaxation: no -B, -F, -E or -R
 override_short_opt( 'B' );
 override_short_opt( 'F' );
 override_short_opt( 'E' );
 override_short_opt( 'R' );
 // nor Block files, whose prefix -p would be: -p is the other form
 override_short_opt( 'p' );
 round_opts = { 0 , 255 , 20 , 3 , 0.5 };
 add_round_options( "                                    1 cuts added, "
		    "2 cuts removed,\n"
		    "                                    4 serious step, "
		    "8 t, 16 box,\n"
		    "                                    32 lower bounds, "
		    "64 level,\n"
		    "                                    128 linear part, "
		    "256 variables\n"
		    "                                    added, 512 variables "
		    "removed\n" ,
		    true );
 short_opts += "N:K:M:V:L:s:l:x:b:d:g:r:a:i:u:t:T:I:p:A:R:B:W:O:X:F:"
	       "C:G:Y:z:Z:P:y:o:f:";
 const std::vector< option > my_opts = {
  { "nvar" , required_argument , nullptr , 'N' } ,
  { "ncmp" , required_argument , nullptr , 'K' } ,
  { "ncut" , required_argument , nullptr , 'M' } ,
  { "pvert" , required_argument , nullptr , 'V' } ,
  { "lb" , required_argument , nullptr , 'L' } ,
  { "stab" , required_argument , nullptr , 's' } ,
  { "level" , required_argument , nullptr , 'l' } ,
  { "box" , required_argument , nullptr , 'x' } ,
  { "linear" , required_argument , nullptr , 'b' } ,
  { "dual" , required_argument , nullptr , 'd' } ,
  { "global" , required_argument , nullptr , 'g' } ,
  { "xref" , required_argument , nullptr , 'r' } ,
  { "aref" , required_argument , nullptr , 'a' } ,
  { "impr" , required_argument , nullptr , 'i' } ,
  { "upcut" , required_argument , nullptr , 'u' } ,
  { "tmin" , required_argument , nullptr , 't' } ,
  { "tmax" , required_argument , nullptr , 'T' } ,
  { "infeas" , required_argument , nullptr , 'I' } ,
  { "pform" , required_argument , nullptr , 'p' } ,
  { "nadd" , required_argument , nullptr , 'A' } ,
  { "nrem" , required_argument , nullptr , 'R' } ,
  { "bsize" , required_argument , nullptr , 'B' } ,
  { "wzero" , required_argument , nullptr , 'W' } ,
  { "pold" , required_argument , nullptr , 'O' } ,
  { "drop" , required_argument , nullptr , 'X' } ,
  { "dropf" , required_argument , nullptr , 'F' } ,
  { "compare" , required_argument , nullptr , 'C' } ,
  { "certbar" , required_argument , nullptr , 'G' } ,
  { "nyvar" , required_argument , nullptr , 'Y' } ,
  { "vscale" , required_argument , nullptr , 'z' } ,
  { "bscale" , required_argument , nullptr , 'Z' } ,
  { "pmean" , required_argument , nullptr , 'P' } ,
  { "plant" , required_argument , nullptr , 'y' } ,
  { "only" , required_argument , nullptr , 'o' } ,
  { "fcut" , required_argument , nullptr , 'f' }
  };
 long_opts.insert( std::prev( long_opts.end() ) , my_opts.begin() ,
		   my_opts.end() );
 help += "  -N, --nvar <n>                  variables [10]\n"
	 "  -K, --ncmp <n>                  hard components [1]\n"
	 "  -M, --ncut <n>                  initial cuts of each "
	 "component [5]\n"
	 "  -V, --pvert <p>                 probability that a cut is "
	 "vertical [0]\n"
	 "  -L, --lb <0|1|2>                a lower bound on each "
	 "component, 2 as\n"
	 "                                  a flat cut g = 0 [0]\n"
	 "  -s, --stab <0|1|2|3|4>          proximal, level, doubly "
	 "stabilized,\n"
	 "                                  none, trust region [0]\n"
	 "  -l, --level <0|1>               the same as -s 0 and -s 2\n"
	 "  -x, --box <0|1|2|10D+S>         box on no, half, all the "
	 "variables,\n"
	 "                                  or on few (D = 1), many (2), all "
	 "(3) on\n"
	 "                                  the lower (S = 1), upper (2), "
	 "both (3)\n"
	 "                                  sides [0]\n"
	 "  -b, --linear <0|1>              a linear part [0]\n"
	 "  -d, --dual <0|1>                the dual master problem [0]\n"
	 "  -g, --global <0|1>              a global lower bound [0]\n"
	 "  -r, --xref <tol>                the first dual master also with "
	 "the\n"
	 "                                  lazy reference of tolerance tol "
	 "[0]\n"
	 "  -a, --aref <r>                  the first master also with the "
	 "exact\n"
	 "                                  constants every r moves [0]\n"
	 "  -i, --impr <eps>                the improvement cutoff eps to all "
	 "the\n"
	 "                                  Solver but the first [none]\n"
	 "  -u, --upcut <eps>               dblUpCutOff C - eps to all the "
	 "Solver\n"
	 "                                  but the first [none]\n"
	 "  -t, --tmin <t>                  t log-uniform in [ tmin , tmax "
	 "]\n"
	 "                                  [ uniform in [ 0.1 , 10.1 ] ]\n"
	 "  -T, --tmax <t>                  [ tmin ]\n"
	 "  -I, --infeas <p>                probability of an empty level "
	 "set [0]\n"
	 "  -p, --pform <0|1>               the first master also in the "
	 "other\n"
	 "                                  form, and the identities of the "
	 "step\n"
	 "                                  scale [0]\n"
	 "  -A, --nadd <n>                  cuts added in a round [-m]\n"
	 "  -R, --nrem <n>                  cuts removed in a round [-m]\n"
	 "  -B, --bsize <n>                 slots of each component "
	 "[3 M + 10]\n"
	 "  -W, --wzero <w>                 cuts with a zero multiplier in "
	 "the last\n"
	 "                                  w solves removed first [0, "
	 "none]\n"
	 "  -O, --pold <p>                  probability of removing such a "
	 "cut [1]\n"
	 "  -X, --drop <r>                  after r rounds, drop the Solver "
	 "slower\n"
	 "                                  in the re-solves than F times "
	 "the\n"
	 "                                  fastest [0, never]\n"
	 "  -F, --dropf <F>                 the factor F of -X [10]\n"
	 "  -C, --compare <0|1|2>           1 compare with the first Solver, "
	 "0\n"
	 "                                  certify each Solver by itself on "
	 "the\n"
	 "                                  sequence of the tester alone, 2 "
	 "both [1]\n"
	 "  -G, --certbar <e>               the bar of the certificate "
	 "[1e-6]\n"
	 "  -Y, --nyvar <n>                 variables added or removed in a "
	 "round [1]\n"
	 "  -z, --vscale <s>                scale of the values [1]\n"
	 "  -Z, --bscale <s>                scale of the box [1]\n"
	 "  -P, --pmean <0|1>               the periods c of -w are mean "
	 "ones, i.e.,\n"
	 "                                  each change with probability 1 / "
	 "c [0]\n"
	 "  -y, --plant <p>                 probability of a pair of vertical "
	 "rows\n"
	 "                                  that empties the master, with -C "
	 "0, 2 [0]\n"
	 "  -o, --only <i[-j],...>          only the entries i (to j) of the "
	 "list\n"
	 "                                  of -S, from 1 [all]\n"
	 "  -f, --fcut <m>                  the vertical rows are the "
	 "feasibility\n"
	 "                                  cuts of a region of m facets "
	 "[0, none]\n";
 process_args( argc , argv , process_specific_arg );
 require_solver_config();

 if( ( nvar < 1 ) || ( ncmp < 1 ) || ( ncut < 0 ) ) {
  cout << "error: nvar and ncmp must be positive, ncut nonnegative" << endl;
  return( 1 );
  }
 if( ( maxcut > 0 ) && ( maxcut < ncut ) ) {
  cout << "error: bsize must not be smaller than ncut" << endl;
  return( 1 );
  }
 if( ( wzero < 0 ) || ( pold < 0 ) || ( pold > 1 ) || ( droprnd < 0 ) ||
     ( dropf < 1 ) ) {
  cout << "error: -W and -X must be nonnegative, -O in [ 0 , 1 ], -F at "
       << "least 1" << endl;
  return( 1 );
  }
 if( ( cmpmode < 0 ) || ( cmpmode > 2 ) || ( certbar <= 0 ) ||
     ( nyvar < 1 ) || ( vscale <= 0 ) || ( bscale <= 0 ) ) {
  cout << "error: -C must be 0, 1 or 2, -G, -Y, -z and -Z positive" << endl;
  return( 1 );
  }
 indep = ( cmpmode != 1 );
 if( ( pmean < 0 ) || ( pmean > 1 ) || ( pplant < 0 ) || ( pplant > 1 ) ||
     ( ( pplant > 0 ) && ( ! indep ) ) || ( fcut < 0 ) ) {
  cout << "error: -P must be 0 or 1, -f nonnegative, -y in [ 0 , 1 ] and "
       << "only with -C 0 or 2" << endl;
  return( 1 );
  }
 if( ( cmpmode == 0 ) && ( cutoffs || dualmode * xref > 0 || aref > 0 ) ) {
  cout << "error: -i, -u, -r and -a compare with the first Solver: not "
       << "with -C 0" << endl;
  return( 1 );
  }
 if( ( lbmode < 0 ) || ( lbmode > 2 ) ||
     ( ( boxmode > 2 ) && ( ( boxmode / 10 < 1 ) || ( boxmode / 10 > 3 ) ||
			    ( boxmode % 10 < 1 ) || ( boxmode % 10 > 3 ) ) ) ) {
  cout << "error: -L must be 0, 1 or 2, -x 0, 1, 2 or 10 D + S with D and "
       << "S in 1, 2, 3" << endl;
  return( 1 );
  }
 if( ( stab < 0 ) || ( stab > 4 ) ) {
  cout << "error: the stabilization must be between 0 and 4" << endl;
  return( 1 );
  }
 // with no stabilization the data alone must bound the master
 if( ( stab == MasterProblemBlock::kNone ) && ( ! full_box() ) &&
     ( ! glbmode ) && ( ( ! lbmode ) || linpart ) ) {
  cout << "error: -s 3 wants -x 2, or -g 1, or -L 1 with -b 0" << endl;
  return( 1 );
  }
 level = ( stab == MasterProblemBlock::kLevel ) ||
	 ( stab == MasterProblemBlock::kDoublyStabilized );
 if( ( tmin < 0 ) || ( tmax < 0 ) ) {
  cout << "error: tmin and tmax must be positive" << endl;
  return( 1 );
  }
 // one of -t and -T alone is a constant t
 if( ( tmin > 0 ) || ( tmax > 0 ) ) {
  if( tmin <= 0 )
   tmin = tmax;
  if( tmax <= 0 )
   tmax = tmin;
  if( tmin > tmax ) {
   cout << "error: tmin must not be larger than tmax" << endl;
   return( 1 );
   }
  }
 // an empty level set needs a level and a lower bound on the model
 if( ( pinf > 0 ) && ( ( ( ! level ) && ( ! indep ) ) ||
		       ( ! ( lbmode || glbmode ) ) ||
		       ( linpart && ( ! glbmode ) && ( ! full_box() ) ) ) ) {
  cout << "error: -I wants -s 1 or 2 (or -C 0, 2), and -L 1 or -g 1, and "
       << "with -b 1 "
       << "either -g 1 or -x 2" << endl;
  return( 1 );
  }
 auto c = Configuration::deserialize( sconf_file );
 auto list =
   dynamic_cast< SimpleConfiguration< std::vector< Configuration * > > * >(
     c );
 if( ! list ) {
  cerr << "Error: " << sconf_file << " is not a list of BlockSolverConfig"
       << endl;
  delete c;
  return( 1 );
  }

 rg.seed( round_opts.seed );
 generate();

 for( int e = 0 ; e < int( list->f_value.size() ) ; ++e ) {
  auto * bsc = list->f_value[ e ];
  // with -o, only the entries asked for
  if( ( ! only.empty() ) &&
      ( std::find( only.begin() , only.end() , e ) == only.end() ) )
   continue;
  if( ! dynamic_cast< BlockSolverConfig * >( bsc ) ) {
   cerr << "Error: an entry of " << sconf_file << " is not a "
	<< "BlockSolverConfig" << endl;
   delete c;
   return( 1 );
   }
  // the Solver that this build has not (e.g., BDMinQuadSolver, an
  // optional module) are taken out, and a BlockSolverConfig left with none
  // is left out
  auto cfg = static_cast< BlockSolverConfig * >( bsc );
  drop_missing_Solvers( cfg , sconf_file , true );
  if( ! cfg->num_ComputeConfig() )
   continue;
  auto mpb = build( bsc );
  if( mpb->get_registered_solvers().empty() ) {
   delete mpb;  // no Solver of this build
   continue;
   }
  const bool cut = ( ! masters.empty() ) && std::isfinite( impr );
  masters.push_back(
    { mpb , bsc , mpb->get_registered_solvers().front()->classname() } );
  masters.back().cut = cut;
  masters.back().dual = dualmode;
  // the same Solver on the lazy reference, right after the first one
  const bool first = ( masters.size() == 1 );
  if( first && dualmode && ( xref > 0 ) ) {
   auto lazy = build( bsc , xref );
   masters.push_back( { lazy , bsc , masters[ 0 ].name + "(xref)" } );
   masters.back().dual = dualmode;
   }
  // and with the exact constants
  if( first && ( aref > 0 ) ) {
   auto exact = build( bsc , 0 , aref );
   masters.push_back( { exact , bsc , masters[ 0 ].name + "(aref)" } );
   masters.back().dual = dualmode;
   }
  // and in the other form
  if( first && pform ) {
   auto other = build( bsc , 0 , 0 , true );
   other_form = int( masters.size() );
   masters.push_back( { other , bsc , masters[ 0 ].name +
			( dualmode ? "(primal)" : "(dual)" ) } );
   masters.back().dual = ! dualmode;
   }
  }
 // with -C 0 one Solver certifies itself
 if( masters.size() < ( cmpmode == 0 ? 1u : 2u ) ) {
  cout << "fewer than two Solver in this build: nothing to compare" << endl;
  for( auto & m : masters )
   delete m.mpb;
  delete c;
  return( 77 );
  }

 bool AllPassed = solve( -1 );
 for( Block::Index rep = 0 ; rep < round_opts.n_repeat ; ++rep ) {
  change( rep );
  AllPassed &= solve( int( rep ) );
  drop_slow( rep );
  }

 if( verbosity_level > 1 )
  for( const auto & m : masters )
   cout << m.name << ": " << m.secs << " s" << endl;

 // with -v 3, the time of the first solve and that of the re-solves
 if( verbosity_level > 2 )
  for( const auto & m : masters ) {
   cout << m.name << " split: first " << m.first << " re-solves "
	<< m.secs - m.first << " over " << std::max( m.nsolve - 1 , 0 )
	<< " mean "
	<< ( m.nsolve > 1 ? ( m.secs - m.first ) / ( m.nsolve - 1 ) : 0.0 )
	<< " s";
   if( m.na )
    cout << " (n.a.)";
   if( m.dropped >= 0 )
    cout << " (dropped after round " << m.dropped << ")";
   cout << endl;
   }

 // the split of the time of each :MILPSolver, and the interface, i.e.,
 // compute() and the solution less the library of the back-end
 if( verbosity_level > 1 )
  for( const auto & m : masters ) {
   auto slv = m.mpb->get_registered_solvers().front();
   if( ! dynamic_cast< MILPSolver * >( slv ) )
    continue;
   const auto & p = m.phase;
   cout << m.name << " phases: compute " << p[ MILPSolver::ePhaseCompute ]
	<< " model " << p[ MILPSolver::ePhaseModel ]
	<< " guts " << p[ MILPSolver::ePhaseGuts ]
	<< " setup " << p[ MILPSolver::ePhaseSetup ]
	<< " solve " << p[ MILPSolver::ePhaseSolve ]
	<< " solution " << p[ MILPSolver::ePhaseSolution ]
	<< " interface " << p[ MILPSolver::ePhaseCompute ] +
	   p[ MILPSolver::ePhaseSolution ] - p[ MILPSolver::ePhaseSetup ] -
	   p[ MILPSolver::ePhaseSolve ] << " s" << endl;
   }

 // with -C 0 and 2, the certificate of each Solver: solves certified,
 // failures, those with no dual solution, the worst gap and feasibility,
 // and the solves per decade of accuracy, -log10 of the worst of gap,
 // primal and dual feasibility (16 for 1e-16 or better)
 if( indep )
  for( const auto & m : masters ) {
   cout << m.name << " cert: " << m.ncert << " solves, " << m.nfail
	<< " failed, " << m.nodual << " with no dual, worst gap " << m.wgap
	<< " feasibility " << m.wfeas << ", decades";
   for( std::size_t i = 0 ; i < m.hist.size() ; ++i )
    if( m.hist[ i ] )
     cout << " " << i << ":" << m.hist[ i ];
   cout << ", empty " << m.nempty << " told " << m.ntold << " untold "
	<< m.nuntold << endl;
   }

 // with -C 0 and 2, the masters of the sequence of the tester, those empty
 // by the level set of -I (which only the level stabilizations see) and by
 // a pair of -y, and those whose trial step is zero
 if( indep )
  cout << "sequence: " << nseq << " masters, empty level set " << nelev
       << ", empty pair " << neplant << ", zero trial step " << nztrial
       << ( fcut ? ", feasibility cuts per master " +
		   std::to_string( double( nfacrow ) / std::max( 1 , nseq ) )
		 : std::string() ) << endl;

 // with -C 0 and 2, the time of each Solver split, as a first
 // approximation, into that of the routine of the library of the back-end
 // that solves (MILPSolver::ePhaseSolve, or all of it if the Solver does
 // not tell it, as BDMinQuadSolver), that of the interface, i.e., the rest
 // of compute() and the reading of the solution (the Modification, the
 // calls of the library that change its model and set it up, whose work
 // may be real, e.g., a factorization), and that of the changes of its
 // master problem by the tester
 if( indep )
  for( const auto & m : masters )
   cout << m.name << " time: solver " << m.tlib << " interface "
	<< m.secs - m.tlib << " changes " << m.tchg << " s" << endl;

 // clang-format off
 if( AllPassed )
  cout << GREEN( All tests passed!! ) << endl;
 else
  cout << RED( Shit happened!! ) << endl;
 // clang-format on

 // detach the Solver, then delete the master problems
 for( auto & m : masters ) {
  static_cast< BlockSolverConfig * >( m.bsc )->clear();
  static_cast< BlockSolverConfig * >( m.bsc )->apply( m.mpb );
  delete m.mpb;
  }
 delete c;

 return( AllPassed ? 0 : 1 );
 }

/*--------------------------------------------------------------------------*/
/*---------------------------- End File test.cpp ---------------------------*/
/*--------------------------------------------------------------------------*/
