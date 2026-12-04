from flask import Flask, request, jsonify, render_template

#start server in PWS by CD to \\wsl.localhost\Ubuntu\home\selvi\doc\lab2026\CPS_Project and python server.py

app = Flask(__name__)

readings = []
MAX_READINGS = 20


@app.route("/", methods=["GET"])
def home():
    return render_template("index.html")


@app.route("/data", methods=["POST"])
def receive_data():

    value = request.get_json()

    if not isinstance(value, dict):
        return "Invalid data", 400

    readings.insert(0, value)

    if len(readings) > MAX_READINGS:
        readings.pop()

    print("Received:", value)

    return "OK", 200


@app.route("/data", methods=["GET"])
def get_data():
    return jsonify(readings)


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
