<?php
if ($_SERVER["PHP_SELF"] === "/admin/index.php") {
    include_once $_SERVER['DOCUMENT_ROOT'].'/config/language.php';

    if (!empty($_POST) && isset($_POST["dstrMgrSubmit"])):
        $link = filter_input(INPUT_POST, 'Link', FILTER_SANITIZE_STRING);
        $refName = filter_input(INPUT_POST, 'RefName', FILTER_SANITIZE_STRING);
        $letter = filter_input(INPUT_POST, 'Letter', FILTER_SANITIZE_STRING);
        $module = filter_input(INPUT_POST, 'Module', FILTER_SANITIZE_STRING);

        if ($link === "LINK") {
            $refName = preg_replace('/[^A-Za-z0-9 ]/', '', $refName);
            $letter = preg_replace('/[^A-Z]/', '', $letter);
            $module = preg_replace('/[^A-Z0-9 ]/', '', $module);
        }

        if (empty($refName) || empty($letter) || empty($module)) {
            echo "Something wrong with your input, try again";
        } else {
            $targetRef = str_pad(substr($refName, 0, 7), 7, " ") . $letter;
            $targetRef = strtoupper($targetRef);
            $module = substr(preg_replace("/[^a-zA-Z0-9]+/", "", $module), 0, 8);

            if (strlen($module) !== 8) {
                $moduleFixedCs = strlen($module) - 1;
                $moduleFixedBand = substr($module, -1);
                $moduleFixedCallPad = str_pad(substr($module, 0, $moduleFixedCs), 7);
                $module = $moduleFixedCallPad . $moduleFixedBand;
            }

            $unlinkCommand = escapeshellcmd("sudo remotecontrold " . escapeshellarg($module) . " unlink");
            $linkCommand = escapeshellcmd("sudo remotecontrold " . escapeshellarg($module) . " link never " . escapeshellarg($targetRef));

            echo "<b>D-Star Link Manager</b>\n";
            echo "<table>\n<tr><th>Command Output</th></tr>\n<tr><td>";

            if ($link === "LINK" && $module !== $targetRef) {
                echo htmlspecialchars(shell_exec($linkCommand));
            } elseif ($link === "LINK" && $module === $targetRef) {
                echo "Cannot link to myself - Aborting link request!";
            } elseif ($link === "UNLINK") {
                echo htmlspecialchars(shell_exec($unlinkCommand));
            }

            echo "</td></tr>\n</table>\n";
        }

        unset($_POST);
        echo '<script type="text/javascript">setTimeout(function() { window.location=window.location;},2000);</script>';

    else:
?>
<b><?php echo htmlspecialchars($lang['d-star_link_manager']);?></b>
<form action="<?php echo htmlspecialchars($_SERVER['PHP_SELF']); ?>" method="post">
<table>
  <tr>
    <th width="150"><a class="tooltip" href="#">Radio Module<span><b>Radio Module</b></span></a></th>
    <th width="180"><a class="tooltip" href="#">Reflector<span><b>Reflector</b></span></a></th>
    <th width="150"><a class="tooltip" href="#">Link / Un-Link<span><b>Link / Un-Link</b></span></a></th>
    <th><a class="tooltip" href="#">Action<span><b>Action</b></span></a></th>
  </tr>
  <tr>
    <td>
    <select name="Module">
    <?php
    $ci = 0;
    for($i = 1; $i < 5; $i++) {
      $param = "repeaterBand" . $i;
      if((isset($configs[$param])) && strlen($configs[$param]) == 1) {
        $ci++;
        if($ci > 1) { $ci = 0; }
        $module = $configs[$param];
        $rcall = sprintf("%-7.7s%-1.1s", $MYCALL, $module);
        $param = "repeaterCall" . $i;
        if(isset($configs[$param])) { $rptrcall = sprintf("%-7.7s%-1.1s", $configs[$param], $module); } else { $rptrcall = $rcall;}
        echo "<option>" . htmlspecialchars($rptrcall) . "</option>\n";
      }
    }
    ?>
    </select>
    </td>
    <td>
    <select name="RefName"
    onchange="if (this.options[this.selectedIndex].value == 'customOption') {
      toggleField(this,this.nextSibling);
      this.selectedIndex='0';
      } ">
    <?php
    $dcsFile = fopen("/usr/local/etc/DCS_Hosts.txt", "r");
    $dplusFile = fopen("/usr/local/etc/DPlus_Hosts.txt", "r");
    $dextraFile = fopen("/usr/local/etc/DExtra_Hosts.txt", "r");

    echo "    <option value=\"" . htmlspecialchars(substr($configs['reflector1'], 0, 6)) . "\" selected=\"selected\">" . htmlspecialchars(substr($configs['reflector1'], 0, 6)) . "</option>\n";
    echo "    <option value=\"customOption\">Text Entry</option>\n";

    while (!feof($dcsFile)) {
        $dcsLine = fgets($dcsFile);
        if (strpos($dcsLine, 'DCS') !== FALSE && strpos($dcsLine, '#') === FALSE) {
            echo "    <option value=\"" . htmlspecialchars(substr($dcsLine, 0, 6)) . "\">" . htmlspecialchars(substr($dcsLine, 0, 6)) . "</option>\n";
        }
        if (strpos($dcsLine, 'XLX') !== FALSE && strpos($dcsLine, '#') === FALSE) {
            echo "    <option value=\"" . htmlspecialchars(substr($dcsLine, 0, 6)) . "\">" . htmlspecialchars(substr($dcsLine, 0, 6)) . "</option>\n";
        }
    }
    fclose($dcsFile);

    while (!feof($dplusFile)) {
        $dplusLine = fgets($dplusFile);
        if (strpos($dplusLine, 'REF') !== FALSE && strpos($dplusLine, '#') === FALSE) {
            echo "    <option value=\"" . htmlspecialchars(substr($dplusLine, 0, 6)) . "\">" . htmlspecialchars(substr($dplusLine, 0, 6)) . "</option>\n";
        }
        if (strpos($dplusLine, 'XRF') !== FALSE && strpos($dplusLine, '#') === FALSE) {
            echo "    <option value=\"" . htmlspecialchars(substr($dplusLine, 0, 6)) . "\">" . htmlspecialchars(substr($dplusLine, 0, 6)) . "</option>\n";
        }
    }
    fclose($dplusFile);

    while (!feof($dextraFile)) {
        $dextraLine = fgets($dextraFile);
        if (strpos($dextraLine, 'XRF') !== FALSE && strpos($dextraLine, '#') === FALSE)
            echo "    <option value=\"" . htmlspecialchars(substr($dextraLine, 0, 6)) . "\">" . htmlspecialchars(substr($dextraLine, 0, 6)) . "</option>\n";
    }
    fclose($dextraFile);
    ?>
    </select><input name="RefName" style="display:none;" disabled="disabled" type="text" size="7" maxlength="7"
            onblur="if(this.value==''){toggleField(this,this.previousSibling);}" />
    <select name="Letter">
    <?php echo "  <option value=\"" . htmlspecialchars(substr($configs['reflector1'], 7)) . "\" selected=\"selected\">" . htmlspecialchars(substr($configs['reflector1'], 7)) . "</option>\n"; ?>
    <option>A</option>
    <option>B</option>
    <option>C</option>
    <option>D</option>
    <option>E</option>
    <option>F</option>
    <option>G</option>
    <option>H</option>
    <option>I</option>
    <option>J</option>
    <option>K</option>
    <option>L</option>
    <option>M</option>
    <option>N</option>
    <option>O</option>
    <option>P</option>
    <option>Q</option>
    <option>R</option>
    <option>S</option>
    <option>T</option>
    <option>U</option>
    <option>V</option>
    <option>W</option>
    <option>X</option>
    <option>Y</option>
    <option>Z</option>
    </select>
    </td>
    <td>
        <input type="radio" name="Link" value="LINK" checked="checked" />Link
        <input type="radio" name="Link" value="UNLINK" />UnLink
    </td>
    <td>
    <input type="submit" name="dstrMgrSubmit" value="Request Change" />
    </td>
  </tr>
</table>
</form>
<?php endif;

exec("pgrep pistar-keeper", $pids);
if (!empty($pids)) {
    echo "<br />\n";
    echo "<b>PiStar-Keeper Logbook</b><input type=button onClick=\"location.href='/admin/pistar-keeper-download.php'\" value=\"Download Logbook\">\n";
    echo "<table>\n";
    echo "  <tr>\n";
    echo "    <th><a class=\"tooltip\" href=\"#\">PiStar-Keeper Log Entries (UTC)<span><b>PiStar-Keeper Log Entries (UTC)</b></span></th>\n";
    echo "  </tr>\n";

    exec("tail -n 5 /var/pistar-keeper/pistar-keeper.log", $lines);
    foreach ($lines as $line) {
        echo "<tr><td align=\"left\">" . htmlspecialchars($line) . "</td></tr>\n";
    }

    echo "</table>\n";
}
}
?>
