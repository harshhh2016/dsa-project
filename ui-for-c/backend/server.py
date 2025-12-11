from flask import Flask, request, jsonify, send_from_directory
import os
import subprocess

app = Flask(__name__, static_folder="../frontend", static_url_path="")

# --------------------------------------------------
# FIXED PATH LOGIC (matches your screenshot folders)
# --------------------------------------------------

CURRENT_DIR = os.path.dirname(os.path.abspath(__file__))           # backend
PROJECT_DIR = os.path.abspath(os.path.join(CURRENT_DIR, ".."))     # ui-for-c
C_DIR = os.path.abspath(os.path.join(PROJECT_DIR, ".."))           # rare_earth_c

C_EXECUTABLE = os.path.join(C_DIR, "graph_cascade.exe")
NODES_FILE   = os.path.join(C_DIR, "nodes.txt")
EDGES_FILE   = os.path.join(C_DIR, "edges.txt")
PROD_FILE    = os.path.join(C_DIR, "production.csv")
FAILED_FILE  = os.path.join(C_DIR, "failed.txt")

# --------------------------------------------------
# FRONTEND ROUTES (serve HTML, JS, CSS)
# --------------------------------------------------

@app.route("/")
def frontend():
    return send_from_directory("../frontend", "index.html")

@app.route("/<path:filename>")
def frontend_files(filename):
    return send_from_directory("../frontend", filename)


# --------------------------------------------------
# BACKEND API
# --------------------------------------------------

@app.route("/run", methods=["POST"])
def run_sim():
    try:
        data = request.json
        scenario = data.get("scenario", "Normal")
        failed_nodes = data.get("failed", "")
        prod_values = data.get("production", {})

        # 1. Write failed.txt
        with open(FAILED_FILE, "w") as f:
            if failed_nodes.strip():
                f.write(failed_nodes.replace(",", "\n"))
            else:
                f.write("")

        # 2. Write production.csv
        if prod_values:
            with open(PROD_FILE, "w") as f:
                f.write("Country,Value\n")
                for k, v in prod_values.items():
                    f.write(f"{k},{v}\n")

        # 3. Run C executable
        result = subprocess.run(
            [C_EXECUTABLE, scenario, NODES_FILE, EDGES_FILE, PROD_FILE, FAILED_FILE],
            capture_output=True,
            text=True
        )

        return jsonify({
            "output": result.stdout,
            "error": result.stderr
        })

    except Exception as e:
        return jsonify({"error": str(e)})


# --------------------------------------------------
# START SERVER
# --------------------------------------------------
if __name__ == "__main__":
    app.run(debug=True)
