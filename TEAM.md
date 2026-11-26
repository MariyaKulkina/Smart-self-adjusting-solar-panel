Required:

Who is responsible for which subsystem. Names, roles, and what each person owns (sensing, firmware, communication, processing/integration).
How often you meet and where decisions are recorded. Meeting day and time, plus the place decisions are written down (e.g. docs/meetings/ or GitHub issues).
How you review each other’s code. For example: branches, pull requests, at least one approval before merging to main.
What happens when someone falls behind. Concrete steps, e.g. tell the team early → re-plan or pair up → agree a recovery plan → inform the instructor.
How you resolve disagreements. For example: decide with evidence (measurements, datasheet) → the subsystem owner decides → team vote → instructor mediates.

Worth adding, because other deliverables depend on it:

Hours log location and format. The course requires a log, and it’s the evidence for the contribution statements.
A backup person for each subsystem, so the team copes if someone is absent.
Definition of done: merged, tested, and documented.

Names: Mariya Kulkina, Svetlana Khodos, Selvi Kesuma, Rui Wang

Meeting notes, 12 Nov 2026
Attendees: Svetlana Khodos, Selvi Kesuma, Rui Wang, Mariya Kulkina

We chose the topic for the final project: a light-sensing self-adjusting solar panel. An ATmega328PB reads a light sensor and turns the solar panel toward the light with a servo motor, and a Raspberry Pi shows the data on an ePaper display. All hardware is our own.

Meeting notes, 26 Nov 2026
Attendees: Svetlana Khodos, Selvi Kesuma, Rui Wang, Mariya Kulkina

We decided to integrate an online dashboard into our project to display the photoresistor and solar panel readings. The solar panel measurements will be sent to the main controller, which will then transmit the data via UART to a second controller equipped with Wi-Fi. This controller will forward the data to a Flask server, where the collected measurements will be displayed on the dashboard.
