[PYTHON]
class Playlist:
    def __init__(self, name):
        self.name = name
        self.items = []

    def add_item(self, item):
        self.items.append(item)

    def get_items(self):
        return self.items
[/PYTHON]
[PHP]
class Playlist
{
    private $name;
    private $items = array();

    public function __construct($name)
    {
        $this->name = $name;
    }

    public function addItem($item)
    {
        $this->items[] = $item;
    }

    public function getItems()
    {
        return $this->items;
    }
}
[/PHP]
[PERL]
package Playlist;

use strict;
use warnings;

sub new {
    my ($class, $name) = @_;
    my $self = { name => $name };
    bless $self, $class;
    return $self;
}

sub add_item {
    my ($self, $item) = @_;
    push @{ $self->{items} }, $item;
}

sub get_items {
    my $self = shift;
    return $self->{items};
}

1;
[/PERL]
[JAVA]
public class Playlist {
    private String name;
    private List<String> items;

    public Playlist(String name) {
        this.name = name;
        items = new ArrayList<>();
    }

    public void addItem(String item) {
        items.add(item);
    }

    public List<String> getItems() {
        return items;
    }
}
[/JAVA]
[CSHARP]
using System;
using System.Collections.Generic;

public class Playlist
{
    private string name;
    private List<string> items;

    public Playlist(string name)
    {
        this.name = name;
        items = new List<string>();
    }

    public void AddItem(string item)
    {
        items.Add(item);
    }

    public List<string> GetItems()
    {
        return items;
    }
}
[/CSHARP]
