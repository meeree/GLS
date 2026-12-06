#include "lsys.hpp"
#include "parser.hpp"
#include "serialize.hpp"
#include "graphics/turtle/renderer.hpp"

#include <cmath>
#include <memory>

float param_hook0 (Symbol const& sym)
{
    return log(sym.params[0]); 
}

float BranchNoise (Symbol const& sym)
{
    const float wave = std::sin(sym.params.at(0) * 12.9898f) * 43758.5453f;
    return wave - std::floor(wave);
}

int main (int argc, char** argv) try
{
    bool render = false;
    const char* input = nullptr;
    const char* count_arg = nullptr;
    const char* output = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        const std::string arg = argv[i];
        if (arg == "--render") render = true;
        else if (arg == "--file")
        {
            if (output || i + 1 == argc || argv[i + 1][0] == '\0' || std::string(argv[i + 1]).compare(0, 2, "--") == 0)
                throw std::runtime_error("--file requires one output path.");
            output = argv[++i];
            render = true;
        }
        else if (arg.compare(0, 2, "--") == 0)
            throw std::runtime_error("Unknown option: " + arg);
        else if (!input) input = argv[i];
        else if (!count_arg) count_arg = argv[i];
        else throw std::runtime_error("Unexpected argument: " + arg);
    }
    if (!input)
    {
        std::cerr << "Usage: gls [--render] file.gls [iterations] [--file output.png]\n";
        return 1;
    }
    int iterations = render ? 5 : 20;
    if (count_arg)
    {
        const std::string count = count_arg;
        std::size_t consumed;
        iterations = std::stoi(count, &consumed);
        if (consumed != count.size() || iterations < 0)
            throw std::runtime_error("Iterations must be a nonnegative integer.");
    }

    LSystem lsys{};
    std::unique_ptr<SymInfo[]> symbols[2];
    std::unique_ptr<float[]> params[2];

    for(int i = 0; i < 2; ++i)
    {
        symbols[i].reset(new SymInfo[SYM_MAX]);
        params[i].reset(new float[PARAM_MAX]);
        lsys.sym_bufs[i] = symbols[i].get();
        lsys.param_bufs[i] = params[i].get();
    }

    Parser p(lsys, {param_hook0, BranchNoise});
    if (!p.Parse(input))
        return 1;

    lsys.SortProds();

    if (render)
    {
        for (int i = 0; i < iterations; ++i)
            lsys.Run();
        RenderTurtle(lsys, output);
        return 0;
    }

	GraphvizWriter gviz("../gviz.dot");
	Serialize::WriteProductions(gviz, lsys);
	gviz.finishAndWrite2PDF("../gviz.pdf");

    lsys.PrintCur();

    for(int i = 0; i < iterations; ++i)
    {
        lsys.Run();
        lsys.PrintCur();
    }

    return 0;
}
catch (const std::exception& error)
{
    std::cerr << "gls: " << error.what() << '\n';
    return 1;
}
