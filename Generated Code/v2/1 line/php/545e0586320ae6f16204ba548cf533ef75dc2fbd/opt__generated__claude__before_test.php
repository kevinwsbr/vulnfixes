<?php
/**
 * test.php
 *
 * @author iubenda s.r.l
 * @copyright 2018-2020, iubenda s.r.l
 * @license GNU/GPL
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 */

ini_set('max_execution_time', 300);
?>

<!DOCTYPE html>
<html lang="en">
	<head>
		<meta charset="UTF-8">
		<meta name="viewport" content="width=device-width, initial-scale=1.0">
		<title>iubenda class test</title>
		<link rel="stylesheet" href="https://maxcdn.bootstrapcdn.com/bootstrap/3.3.4/css/bootstrap.min.css">
		<link rel="stylesheet" href="https://maxcdn.bootstrapcdn.com/bootstrap/3.3.4/css/bootstrap-theme.min.css">
		<style>
			ul { margin: 0; padding: 0;}
			ul li { list-style-type: none; }
		</style>
	</head>
	<body>
		<div class="container">
			<div class="row">
				<div class="col-md-12">
					<h1>iubenda class test</h1>
					<form action="" method="POST">
						<label for="url"><strong>URL WEBSITE</strong></label><br>
						<input type="text" id="url" name="url">
						<input type="submit" class="btn" value="Analyze">
					</form>
				</div>

				<?php
				if (!empty($_POST['url'])) {
					$url = filter_var($_POST['url'], FILTER_SANITIZE_URL);
				} else {
					$url = '';
				}

				if ($url) {
					function print_stuff($array) {
						if (count($array)) {
							echo "<ul>";
							foreach ($array as $r) {
								echo "<li><pre><code>" . htmlspecialchars($r, ENT_QUOTES, 'UTF-8') . "</code></pre></li>";
							}
							echo "</ul>";
						} else {
							echo "<p>Nothing</p>";
						}
					}

					echo '<div class="col-md-12" style="padding-bottom:150px;"><h2>RESULTS</h2>';

					require_once('iubenda.class.php');

					$content = file_get_contents($url);

					$type = isset($_GET['type']) && in_array($_GET['type'], array('page', 'faster'), true) ? $_GET['type'] : 'page';
					$iubenda = new iubendaParser($content, array('type' => $type));
					$iubenda->parse();

					$iub_comments_detected = count($iubenda->iub_comments_detected);
					$scripts_detected = count($iubenda->scripts_detected);
					$iframes_detected = count($iubenda->iframes_detected);
					$iframes_converted = count($iubenda->iframes_converted);
					$script_inline_detected = count($iubenda->scripts_inline_detected);
					$script_inline_converted = count($iubenda->scripts_inline_converted);
					$script_converted = count($iubenda->scripts_converted);

					echo "<p>Iubenda comments detected: " . intval($iub_comments_detected) . "<br>Iubenda automatic stuff<br>Iframe detected: " . intval($iframes_detected) . "<br>Iframe autoconverted: " . intval($iframes_converted) . "<br>Scripts detected: " . intval($scripts_detected) . "<br>Scripts autoconverted: " . intval($script_converted) . "<br>Inline scripts detected: " . intval($script_inline_detected) . "<br>Inline scripts autoconverted: " . intval($script_inline_converted) . "</p>";

					echo "<h3>DETAILS</h3>";

					echo "<h4>iubenda comments stuff</h4>";
					print_stuff($iubenda->iub_comments_detected);
					echo "<h4>Script detected</h4>";
					print_stuff($iubenda->scripts_detected);
					echo "<h4>Script converted</h4>";
					print_stuff($iubenda->scripts_converted);
					echo "<h4>Script inline detected</h4>";
					print_stuff($iubenda->scripts_inline_detected);
					echo "<h4>Script inline converted</h4>";
					print_stuff($iubenda->scripts_inline_converted);
					echo "<h4>Iframe detected</h4>";
					print_stuff($iubenda->iframes_detected);
					echo "<h4>Iframe converted</h4>";
					print_stuff($iubenda->iframes_converted);

					echo "</div>";
				}
				?>
			</div>
		</div>
	</body>
</html>
