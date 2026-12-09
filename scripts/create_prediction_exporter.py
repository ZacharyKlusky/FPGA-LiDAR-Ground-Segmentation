from pathlib import Path

source = Path("test/testbench/ground_classify_v3_real.cpp")
destination = Path("build_u280/visualization/export_predictions.cpp")

code = source.read_text()

def replace_once(old, new):
    global code
    if code.count(old) != 1:
        raise RuntimeError(f"Expected exactly one occurrence: {old}")
    code = code.replace(old, new, 1)

replace_once(
    "constexpr int MAX_POINTS = 4096;",
    """constexpr int MAX_POINTS = 4096;

static std::ofstream prediction_file;"""
)

replace_once(
    "int pred = predictions[j];",
    """int pred = predictions[j];

            const auto& p = points[indices[j]];

            prediction_file
                << indices[j] << ","
                << p.x << ","
                << p.y << ","
                << p.z << ","
                << p.intensity << ","
                << (labels[indices[j]] & 0xFFFF) << ","
                << truth << ","
                << pred << "\\n";"""
)

replace_once(
    "Metrics m = evaluate(",
    """fs::path output_dir = "build_u280/visualization/data";
            fs::create_directories(output_dir);

            prediction_file.open(
                output_dir / (scan.stem().string() + ".csv"));

            if (!prediction_file)
                throw std::runtime_error("Cannot open prediction CSV");

            prediction_file << std::setprecision(9);
            prediction_file
                << "index,x,y,z,intensity,semantic_class,truth,prediction\\n";

            Metrics m = evaluate("""
)

replace_once(
    "print_metrics(scan.stem().string(), m);",
    """prediction_file.close();

            if (!prediction_file)
                throw std::runtime_error("Prediction CSV write failed");

            print_metrics(scan.stem().string(), m);"""
)

destination.parent.mkdir(parents=True, exist_ok=True)
destination.write_text(code)

print("Generated:", destination)
