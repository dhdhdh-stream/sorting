#include "solution_wrapper.h"

#include "constants.h"
#include "predict_network.h"
#include "scope.h"
#include "scope_node.h"
#include "solution.h"
#include "transition_network.h"

using namespace std;

SolutionWrapper::SolutionWrapper(ProblemType* problem_type) {
	this->solution = new Solution();
	this->solution->init(problem_type);

	this->previous_solution = new Solution(this->solution);

	this->best_solution = new Solution(this->solution);

	this->iters_since_update = 0;
	this->num_predict_hits = 0;
	this->num_predict_misses = 0;

	this->experiment_iters = vector<int>(DIVERSITY, 0);

	this->ramp_tracker = vector<map<BranchNode*, bool>>(this->solution->scopes.size());

	this->experiment_histories = vector<map<AbstractExperiment*, AbstractExperimentHistory*>>(DIVERSITY);

	this->train_iter_index = 0;

	#if defined(MDEBUG) && MDEBUG
	this->run_index = 0;
	#endif /* MDEBUG */
}

SolutionWrapper::SolutionWrapper(std::string path,
								 std::string name) {
	ifstream input_file;
	input_file.open(path + name);

	this->solution = new Solution();
	this->solution->load(input_file);

	this->previous_solution = new Solution();
	this->previous_solution->load(input_file);

	this->best_solution = new Solution();
	this->best_solution->load(input_file);

	input_file.close();

	this->iters_since_update = 0;
	this->num_predict_hits = 0;
	this->num_predict_misses = 0;

	this->experiment_iters = vector<int>(DIVERSITY, 0);

	this->ramp_tracker = vector<map<BranchNode*, bool>>(this->solution->scopes.size());

	this->experiment_histories = vector<map<AbstractExperiment*, AbstractExperimentHistory*>>(DIVERSITY);

	this->train_iter_index = 0;

	#if defined(MDEBUG) && MDEBUG
	this->run_index = 0;
	#endif /* MDEBUG */
}

SolutionWrapper::~SolutionWrapper() {
	delete this->solution;
	delete this->previous_solution;
	delete this->best_solution;
}

bool SolutionWrapper::is_done() {
	return this->solution->timestamp == -1;
}

void SolutionWrapper::clean_scopes() {
	this->solution->clean_scopes();
}

void SolutionWrapper::combine(string other_path,
							  string other_name,
							  int starting_num_scopes) {
	ifstream input_file;
	input_file.open(other_path + other_name);

	Solution* other = new Solution();
	other->load(input_file);

	input_file.close();

	for (int o_index = 0; o_index < (int)other->scopes.size(); o_index++) {
		Scope* new_scope = other->scopes[o_index];

		this->solution->scopes.push_back(new_scope);
		new_scope->id = (int)this->solution->scopes.size()-1;

		this->ramp_tracker.push_back(map<BranchNode*, bool>());

		for (int s_index = 0; s_index < starting_num_scopes; s_index++) {
			Scope* scope = this->solution->scopes[s_index];

			scope->child_scopes.push_back(other->scopes[o_index]);

			ScopeNode* new_scope_node = new ScopeNode();
			new_scope_node->parent = scope;
			new_scope_node->id = scope->node_counter;
			scope->node_counter++;
			scope->nodes[new_scope_node->id] = new_scope_node;

			new_scope_node->is_generic = true;

			new_scope_node->in_network = new TransitionNetwork(NUM_STATES,
															   NUM_STATES);

			new_scope_node->scope = new_scope;

			new_scope_node->out_network = new TransitionNetwork(NUM_STATES,
																NUM_STATES);

			new_scope_node->predict_network = new PredictNetwork(NUM_STATES);

			new_scope_node->average_instances_per_run = 1.0;
			new_scope_node->average_instances_per_hit = 1.0;
			new_scope_node->val_average = this->solution->curr_score;

			new_scope_node->predict_rate = 0.5;

			new_scope_node->next_node_id = -1;
			new_scope_node->next_node = NULL;

			scope->generic_scope_nodes.push_back(new_scope_node);
		}

		for (int l_index = 0; l_index < (int)TRAIN_NEW_NUM_DATAPOINTS.size(); l_index++) {
			new_scope->train_new_last_scores[l_index].clear();
		}
	}

	other->scopes.clear();

	delete other;

	for (int scope_index = 0; scope_index < (int)this->solution->scopes.size(); scope_index++) {
		this->solution->scopes[scope_index]->id = scope_index;
	}

	this->solution->timestamp = 0;
}

void SolutionWrapper::save(string path,
						   string name) {
	ofstream output_file;
	output_file.open(path + "temp_" + name);

	this->solution->save(output_file);

	this->previous_solution->save(output_file);

	this->best_solution->save(output_file);

	output_file.close();

	string oldname = path + "temp_" + name;
	string newname = path + name;
	rename(oldname.c_str(), newname.c_str());
}

void SolutionWrapper::save_for_display(string path,
									   string name) {
	ofstream output_file;
	output_file.open(path + "temp_" + name);

	this->solution->save_for_display(output_file);

	output_file.close();

	string oldname = path + "temp_" + name;
	string newname = path + name;
	rename(oldname.c_str(), newname.c_str());
}
