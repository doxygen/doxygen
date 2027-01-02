<?php
// objective: test that a type ending with >> in a @var command is parsed correctly
// check: class_help.xml

/** A class. */
class Help
{
  /**
   * The help stack
   *
   * @var array<string, array<string, string>> $stack
   */
  public array $stack = [];
}
