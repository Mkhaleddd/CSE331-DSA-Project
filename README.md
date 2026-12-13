CSE331: XML Editor & Social Network Analyzer (xml_editor)A desktop application built for CSE331 (Data Structures and Algorithms) that parses, validates, formats, converts, and compresses XML files representing a social network, and analyzes user-follower relationships using custom data structures and graph algorithms.FeaturesLevel 1 — XML Processing & CompressionConsistency Check & Auto-Fix (verify): Detects missing, unclosed, or mismatched XML tags along with line numbers using a custom stack, and optionally repairs errors (-f).XML Formatting / Prettifying (format): Parses XML into a custom n-ary tree and outputs properly indented hierarchical XML.XML-to-JSON Conversion (json): Converts the XML tree into valid, formatted JSON (handling repeated elements such as <post> and <follower> as JSON arrays).Minification (mini): Strips unnecessary whitespace and newlines to reduce XML file size.Compression & Decompression (compress / decompress): Compresses XML data into .comp format and losslessly restores it back to .xml.Level 2 — Social Network Graph & SearchNetwork Graph Construction & Visualization (draw): Models users, posts, and follower relationships as a directed graph and exports a visual diagram (output_file.jpg).Most Influential User (most_influencer): Identifies the user with the highest number of followers.Most Active User (most_active): Identifies the user with the highest overall network connectivity.Mutual Followers (mutual): Finds common followers shared among $n$ specified user IDs.Follower Suggestions (suggest): Recommends new users to follow based on a 2-hop traversal (followers of followers).Post Search (search): Searches across all user posts by keyword (-w) or topic (-t).Operation Modes1. Command-Line Interface (CLI)Run xml_editor directly from the terminal:# Level 1 Commands
xml_editor verify -i input_file.xml [-f -o output_file.xml]
xml_editor format -i input_file.xml -o output_file.xml
xml_editor json -i input_file.xml -o output_file.json
xml_editor mini -i input_file.xml -o output_file.xml
xml_editor compress -i input_file.xml -o output_file.comp
xml_editor decompress -i input_file.comp -o output_file.xml

# Level 2 Commands
xml_editor draw -i input_file.xml -o output_file.jpg
xml_editor most_active -i input_file.xml
xml_editor most_influencer -i input_file.xml
xml_editor mutual -i input_file.xml -ids 1,2,3
xml_editor suggest -i input_file.xml -id 1
xml_editor search -w word -i input_file.xml
xml_editor search -t topic -i input_file.xml
2. Graphical User Interface (GUI)Load an XML file via file browser or paste/edit XML directly in the input text area.Trigger any Level 1 or Level 2 operation with dedicated action buttons.Inspect formatted results in a read-only output viewer or view the rendered network graph.Save operation outputs to a user-chosen file path.
